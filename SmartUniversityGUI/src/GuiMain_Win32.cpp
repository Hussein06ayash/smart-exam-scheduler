// ---------------------------------------------------------------------------
// GuiMain_Win32 - Windows entry point of the GUI: creates the window and the
// DirectX 11 device, handles DPI scaling and runs the render loop. Everything
// the user sees is drawn by App (App.cpp and the pages).
//
// Command line:
//   SmartUniversityGUI.exe [--data <folder>] [--screenshots <folder>]
//     --data         use another data folder (same as the console program)
//     --screenshots  visit every page, save one .bmp per view and exit
//                    (read-only: no JSON file is modified) - used for testing
//
// Based on the official Dear ImGui example "example_win32_directx11".
// ---------------------------------------------------------------------------
// Our headers come BEFORE <windows.h>: windows.h defines macros with common
// names (small, near, far, DrawText, ...) that must not rename our code.
#include "App.h"
#include "Theme.h"
#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include "resource.h"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <d3d11.h>
#include <shellapi.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "shell32.lib")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace {

ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_context = nullptr;
IDXGISwapChain* g_swapChain = nullptr;
ID3D11RenderTargetView* g_renderTarget = nullptr;
bool g_occluded = false;
UINT g_resizeWidth = 0;
UINT g_resizeHeight = 0;
float g_pendingDpiScale = 0.0f;

void createRenderTarget() {
    ID3D11Texture2D* backBuffer = nullptr;
    if (SUCCEEDED(g_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer))) && backBuffer != nullptr) {
        g_device->CreateRenderTargetView(backBuffer, nullptr, &g_renderTarget);
        backBuffer->Release();
    }
}

void cleanupRenderTarget() {
    if (g_renderTarget != nullptr) {
        g_renderTarget->Release();
        g_renderTarget = nullptr;
    }
}

bool createDevice(HWND hwnd) {
    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    D3D_FEATURE_LEVEL obtained;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 2, D3D11_SDK_VERSION,
                                               &sd, &g_swapChain, &g_device, &obtained, &g_context);
    if (hr == DXGI_ERROR_UNSUPPORTED) {
        // No suitable GPU (e.g. a remote desktop): fall back to the WARP software renderer.
        hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, levels, 2, D3D11_SDK_VERSION, &sd,
                                           &g_swapChain, &g_device, &obtained, &g_context);
    }
    if (FAILED(hr)) {
        return false;
    }
    createRenderTarget();
    return true;
}

void cleanupDevice() {
    cleanupRenderTarget();
    if (g_swapChain != nullptr) {
        g_swapChain->Release();
        g_swapChain = nullptr;
    }
    if (g_context != nullptr) {
        g_context->Release();
        g_context = nullptr;
    }
    if (g_device != nullptr) {
        g_device->Release();
        g_device = nullptr;
    }
}

LRESULT WINAPI windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam)) {
        return 1;
    }
    switch (msg) {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED) {
            return 0;
        }
        g_resizeWidth = static_cast<UINT>(LOWORD(lParam));
        g_resizeHeight = static_cast<UINT>(HIWORD(lParam));
        return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO* info = reinterpret_cast<MINMAXINFO*>(lParam);
        const float scale = ImGui_ImplWin32_GetDpiScaleForHwnd(hwnd);
        info->ptMinTrackSize.x = static_cast<LONG>(1080.0f * scale);
        info->ptMinTrackSize.y = static_cast<LONG>(680.0f * scale);
        return 0;
    }
    case WM_DPICHANGED: {
        g_pendingDpiScale = static_cast<float>(HIWORD(wParam)) / 96.0f;
        const RECT* suggested = reinterpret_cast<const RECT*>(lParam);
        SetWindowPos(hwnd, nullptr, suggested->left, suggested->top, suggested->right - suggested->left,
                     suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) { // no ALT application menu
            return 0;
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

std::wstring widen(const std::string& text) {
    if (text.empty()) {
        return std::wstring();
    }
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring out(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), out.data(), length);
    return out;
}

std::string narrow(const std::wstring& text) {
    if (text.empty()) {
        return std::string();
    }
    const int length = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<std::size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), out.data(), length, nullptr, nullptr);
    return out;
}

// Opens a folder in Explorer or a file with its default program (the browser
// for .html). Files without a default program (.json, .txt) open in Notepad.
void openWithShell(const std::string& path) {
    std::filesystem::path target(widen(path));
    target.make_preferred();
    const HINSTANCE result = ShellExecuteW(nullptr, L"open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    std::error_code ec;
    if (reinterpret_cast<INT_PTR>(result) <= 32 && !std::filesystem::is_directory(target, ec)) {
        const std::wstring argument = L"\"" + target.wstring() + L"\"";
        ShellExecuteW(nullptr, L"open", L"notepad.exe", argument.c_str(), nullptr, SW_SHOWNORMAL);
    }
}

void applyScale(float scale) {
    theme::loadFonts(scale);
    theme::applyStyle(scale);
}

// Copies the back buffer to the CPU and writes it as a 24-bit .bmp file.
bool captureBackBuffer(const std::filesystem::path& file) {
    ID3D11Texture2D* backBuffer = nullptr;
    if (FAILED(g_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer))) || backBuffer == nullptr) {
        return false;
    }
    D3D11_TEXTURE2D_DESC desc;
    backBuffer->GetDesc(&desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    desc.MiscFlags = 0;
    ID3D11Texture2D* staging = nullptr;
    bool ok = SUCCEEDED(g_device->CreateTexture2D(&desc, nullptr, &staging)) && staging != nullptr;
    if (ok) {
        g_context->CopyResource(staging, backBuffer);
        D3D11_MAPPED_SUBRESOURCE mapped;
        ok = SUCCEEDED(g_context->Map(staging, 0, D3D11_MAP_READ, 0, &mapped));
        if (ok) {
            const int w = static_cast<int>(desc.Width);
            const int h = static_cast<int>(desc.Height);
            const int rowBytes = (w * 3 + 3) & ~3;
            BITMAPFILEHEADER fh = {};
            BITMAPINFOHEADER ih = {};
            fh.bfType = 0x4D42;
            fh.bfOffBits = static_cast<DWORD>(sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER));
            fh.bfSize = fh.bfOffBits + static_cast<DWORD>(rowBytes * h);
            ih.biSize = static_cast<DWORD>(sizeof(BITMAPINFOHEADER));
            ih.biWidth = w;
            ih.biHeight = h; // bottom-up
            ih.biPlanes = 1;
            ih.biBitCount = 24;
            ih.biCompression = BI_RGB;
            std::ofstream out(file, std::ios::binary);
            out.write(reinterpret_cast<const char*>(&fh), sizeof fh);
            out.write(reinterpret_cast<const char*>(&ih), sizeof ih);
            std::vector<unsigned char> row(static_cast<std::size_t>(rowBytes), 0);
            const unsigned char* pixels = static_cast<const unsigned char*>(mapped.pData);
            for (int y = h - 1; y >= 0; --y) {
                const unsigned char* src = pixels + static_cast<std::size_t>(y) * mapped.RowPitch;
                for (int x = 0; x < w; ++x) {
                    row[static_cast<std::size_t>(x) * 3 + 0] = src[x * 4 + 2];
                    row[static_cast<std::size_t>(x) * 3 + 1] = src[x * 4 + 1];
                    row[static_cast<std::size_t>(x) * 3 + 2] = src[x * 4 + 0];
                }
                out.write(reinterpret_cast<const char*>(row.data()), rowBytes);
            }
            ok = static_cast<bool>(out);
            g_context->Unmap(staging, 0);
        }
        staging->Release();
    }
    backBuffer->Release();
    return ok;
}

} // namespace

int WINAPI wWinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE, _In_ PWSTR, _In_ int) {
    // ---- command line ----
    std::string dataOverride;
    std::filesystem::path screenshotDir;
    {
        int argc = 0;
        LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        for (int i = 1; argv != nullptr && i < argc; ++i) {
            const std::wstring arg = argv[i];
            if (arg == L"--data" && i + 1 < argc) {
                dataOverride = narrow(argv[++i]);
            } else if (arg == L"--screenshots" && i + 1 < argc) {
                screenshotDir = argv[++i];
            }
        }
        LocalFree(argv);
    }
    const bool screenshotMode = !screenshotDir.empty();

    // ---- window ----
    ImGui_ImplWin32_EnableDpiAwareness();
    const float startScale = ImGui_ImplWin32_GetDpiScaleForMonitor(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY));
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_CLASSDC;
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_APPICON));
    wc.hIconSm = LoadIconW(instance, MAKEINTRESOURCEW(IDI_APPICON));
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"SmartUniversityGUI";
    RegisterClassExW(&wc);

    RECT work = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    const int workW = work.right - work.left;
    const int workH = work.bottom - work.top;
    const int wantW = static_cast<int>(1440.0f * startScale);
    const int wantH = static_cast<int>(900.0f * startScale);
    const bool maximize = wantW > workW - 40 || wantH > workH - 40;
    const int w = std::min(wantW, workW);
    const int h = std::min(wantH, workH);
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"Smart University Exam Scheduler", WS_OVERLAPPEDWINDOW,
                              work.left + (workW - w) / 2, work.top + (workH - h) / 2, w, h, nullptr, nullptr, instance,
                              nullptr);
    if (hwnd == nullptr || !createDevice(hwnd)) {
        cleanupDevice();
        MessageBoxW(nullptr, L"Could not create a DirectX 11 device for the window.", L"Smart University Exam Scheduler",
                    MB_ICONERROR | MB_OK);
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }
    ShowWindow(hwnd, maximize ? SW_SHOWMAXIMIZED : SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    // ---- Dear ImGui ----
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; // nothing to remember between runs: the layout is fixed
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_device, g_context);
    applyScale(ImGui_ImplWin32_GetDpiScaleForHwnd(hwnd));

    App::openWithSystem = openWithShell;
    int exitCode = 0;
    try {
        App app(DataStore::locateDataDirectory(dataOverride), screenshotMode);
        app.startup();

        std::vector<App::TourShot> tour;
        std::size_t tourIndex = 0;
        int tourFrame = 0;
        std::ofstream tourLog;
        if (screenshotMode) {
            std::error_code ec;
            std::filesystem::create_directories(screenshotDir, ec);
            tour = app.screenshotTour();
            tourLog.open(screenshotDir / "screenshots.txt");
            tourLog << "Smart University GUI screenshot tour\n";
            tourLog << "data folder: " << app.store().absoluteDirectory() << "\n";
            tourLog << "dpi scale: " << theme::scale() << "\n";
            if (!tour.empty()) {
                tour.front().prepare(app);
            }
        }

        bool done = false;
        while (!done) {
            MSG msg;
            while (PeekMessageW(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
                if (msg.message == WM_QUIT) {
                    done = true;
                }
            }
            if (done) {
                break;
            }
            // Minimized or hidden window: wait instead of drawing (the screenshot
            // tour keeps drawing, so it also works while the screen is locked).
            if (!screenshotMode && g_occluded && g_swapChain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED) {
                Sleep(10);
                continue;
            }
            g_occluded = false;
            if (g_resizeWidth != 0 && g_resizeHeight != 0) {
                cleanupRenderTarget();
                g_swapChain->ResizeBuffers(0, g_resizeWidth, g_resizeHeight, DXGI_FORMAT_UNKNOWN, 0);
                g_resizeWidth = g_resizeHeight = 0;
                createRenderTarget();
            }
            if (g_pendingDpiScale > 0.0f) {
                applyScale(g_pendingDpiScale);
                ImGui_ImplDX11_InvalidateDeviceObjects();
                ImGui_ImplDX11_CreateDeviceObjects();
                g_pendingDpiScale = 0.0f;
            }

            ImGui_ImplDX11_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();
            app.frame();
            ImGui::Render();
            const float clear[4] = {0.953f, 0.961f, 0.976f, 1.0f};
            g_context->OMSetRenderTargets(1, &g_renderTarget, nullptr);
            g_context->ClearRenderTargetView(g_renderTarget, clear);
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

            if (screenshotMode) {
                if (tourIndex >= tour.size()) {
                    done = true;
                } else if (++tourFrame >= 8) {
                    const std::filesystem::path file = screenshotDir / (tour[tourIndex].name + ".bmp");
                    const bool saved = captureBackBuffer(file);
                    tourLog << (saved ? "saved  " : "FAILED ") << file.filename().string() << "\n";
                    tourFrame = 0;
                    if (++tourIndex < tour.size()) {
                        tour[tourIndex].prepare(app);
                    } else {
                        tourLog << "done: " << tour.size() << " views\n";
                        done = true;
                    }
                }
            }
            const HRESULT hr = g_swapChain->Present(1, 0);
            g_occluded = hr == DXGI_STATUS_OCCLUDED;
        }
        if (!screenshotMode) {
            app.save();
        }
    } catch (const std::exception& error) {
        const std::wstring message = L"The program stopped because of an unexpected problem:\n\n" + widen(error.what()) +
                                     L"\n\nYour data was saved after the last successful change.";
        MessageBoxW(hwnd, message.c_str(), L"Smart University Exam Scheduler", MB_ICONERROR | MB_OK);
        exitCode = 1;
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    cleanupDevice();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return exitCode;
}
