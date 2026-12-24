// Theme - colors, fonts and spacing of the GUI.
#include "Theme.h"

#include "EmbeddedFonts.h"
#include "Icons.h"

#include <algorithm>

namespace theme {
namespace {

FontSet g_fonts;
float g_scale = 1.0f;

// Latin text + the typographic characters the GUI prints (dashes, arrows, dots, check marks).
const ImWchar kTextRanges[] = {
    0x0020, 0x00FF, // Basic Latin + Latin-1
    0x2010, 0x2027, // dashes, quotes, bullet, ellipsis
    0x2030, 0x203A, //
    0x2190, 0x2199, // arrows
    0x2212, 0x2212, // minus
    0x2248, 0x2248, //
    0x2260, 0x2265, // not equal, <=, >=
    0x25CB, 0x25CF, // circles
    0x2713, 0x2715, // check / cross
    0,
};
const ImWchar kIconRanges[] = {ICON_RANGE_MIN, ICON_RANGE_MAX, 0};

ImFont* addText(const char* base85, float size, bool withIcons) {
    ImGuiIO& io = ImGui::GetIO();
    ImFontConfig cfg;
    cfg.OversampleH = 2;
    cfg.OversampleV = 2;
    cfg.RasterizerDensity = 1.0f;
    ImFont* font = io.Fonts->AddFontFromMemoryCompressedBase85TTF(base85, size, &cfg, kTextRanges);
    if (withIcons) {
        ImFontConfig icons;
        icons.MergeMode = true;
        icons.PixelSnapH = true;
        icons.OversampleH = 2;
        icons.OversampleV = 2;
        icons.GlyphMinAdvanceX = size * 1.15f; // icons line up in columns
        icons.GlyphOffset = ImVec2(0.0f, size * 0.02f);
        io.Fonts->AddFontFromMemoryCompressedBase85TTF(fonts::iconsBase85(), size * 0.86f, &icons, kIconRanges);
    }
    return font;
}

ImU32 fromRgb(int r, int g, int b) { return IM_COL32(r, g, b, 255); }

const ImU32 kSlotColors[] = {
    fromRgb(228, 87, 46),  fromRgb(47, 127, 216), fromRgb(242, 177, 52), fromRgb(31, 158, 137),
    fromRgb(138, 92, 208), fromRgb(224, 85, 143), fromRgb(92, 107, 122), fromRgb(140, 109, 31),
    fromRgb(0, 131, 143),  fromRgb(192, 57, 43),  fromRgb(57, 73, 171),  fromRgb(85, 139, 47),
};
constexpr int kSlotColorCount = static_cast<int>(sizeof(kSlotColors) / sizeof(kSlotColors[0]));

} // namespace

const FontSet& fonts() { return g_fonts; }
float scale() { return g_scale; }

void loadFonts(float dpiScale) {
    g_scale = std::max(0.5f, dpiScale);
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();
    const float s = g_scale;
    g_fonts.body = addText(fonts::interRegularBase85(), 15.0f * s, true);
    g_fonts.bodyBold = addText(fonts::interSemiBoldBase85(), 15.0f * s, true);
    g_fonts.caption = addText(fonts::interRegularBase85(), 13.0f * s, true);
    g_fonts.captionBold = addText(fonts::interSemiBoldBase85(), 13.0f * s, true);
    g_fonts.heading = addText(fonts::interSemiBoldBase85(), 19.0f * s, true);
    g_fonts.title = addText(fonts::interSemiBoldBase85(), 26.0f * s, false);
    g_fonts.number = addText(fonts::interSemiBoldBase85(), 30.0f * s, false);
    {
        ImFontConfig cfg;
        cfg.OversampleH = 2;
        cfg.OversampleV = 2;
        g_fonts.mono = io.Fonts->AddFontFromMemoryCompressedBase85TTF(fonts::monoBase85(), 14.0f * s, &cfg);
    }
    {
        ImFontConfig cfg;
        cfg.PixelSnapH = true;
        cfg.OversampleH = 2;
        cfg.OversampleV = 2;
        g_fonts.icon = io.Fonts->AddFontFromMemoryCompressedBase85TTF(fonts::iconsBase85(), 17.0f * s, &cfg, kIconRanges);
    }
    io.FontDefault = g_fonts.body;
    io.Fonts->Build();
}

void applyStyle(float dpiScale) {
    g_scale = std::max(0.5f, dpiScale);
    ImGuiStyle style;
    ImGui::StyleColorsLight(&style);

    style.WindowPadding = ImVec2(0, 0);
    style.FramePadding = ImVec2(10, 7);
    style.CellPadding = ImVec2(10, 5);
    style.ItemSpacing = ImVec2(10, 8);
    style.ItemInnerSpacing = ImVec2(8, 6);
    style.IndentSpacing = 18;
    style.ScrollbarSize = 12;
    style.GrabMinSize = 12;
    style.WindowBorderSize = 0;
    style.ChildBorderSize = 1;
    style.PopupBorderSize = 1;
    style.FrameBorderSize = 1;
    style.TabBorderSize = 0;
    style.WindowRounding = 10;
    style.ChildRounding = 10;
    style.FrameRounding = 7;
    style.PopupRounding = 10;
    style.ScrollbarRounding = 8;
    style.GrabRounding = 7;
    style.TabRounding = 7;
    style.SeparatorTextBorderSize = 1;
    style.WindowTitleAlign = ImVec2(0.0f, 0.5f);
    style.SelectableTextAlign = ImVec2(0.0f, 0.5f);
    style.AntiAliasedLines = true;
    style.AntiAliasedFill = true;
    style.ScaleAllSizes(g_scale);

    ImVec4* c = style.Colors;
    c[ImGuiCol_Text] = toVec4(color::text);
    c[ImGuiCol_TextDisabled] = toVec4(color::textFaint);
    c[ImGuiCol_WindowBg] = toVec4(color::background);
    c[ImGuiCol_ChildBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_PopupBg] = toVec4(color::surface);
    c[ImGuiCol_Border] = toVec4(color::border);
    c[ImGuiCol_BorderShadow] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_FrameBg] = toVec4(color::surface);
    c[ImGuiCol_FrameBgHovered] = toVec4(color::surfaceAlt);
    c[ImGuiCol_FrameBgActive] = toVec4(color::surfaceAlt);
    c[ImGuiCol_TitleBg] = toVec4(color::surface);
    c[ImGuiCol_TitleBgActive] = toVec4(color::surface);
    c[ImGuiCol_TitleBgCollapsed] = toVec4(color::surface);
    c[ImGuiCol_MenuBarBg] = toVec4(color::surface);
    c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab] = toVec4(color::borderStrong);
    c[ImGuiCol_ScrollbarGrabHovered] = toVec4(color::textFaint);
    c[ImGuiCol_ScrollbarGrabActive] = toVec4(color::textMuted);
    c[ImGuiCol_CheckMark] = toVec4(color::accent);
    c[ImGuiCol_SliderGrab] = toVec4(color::accent);
    c[ImGuiCol_SliderGrabActive] = toVec4(color::accentActive);
    c[ImGuiCol_Button] = toVec4(color::surface);
    c[ImGuiCol_ButtonHovered] = toVec4(color::neutralSoft);
    c[ImGuiCol_ButtonActive] = toVec4(color::border);
    c[ImGuiCol_Header] = toVec4(color::accentSoft);
    c[ImGuiCol_HeaderHovered] = toVec4(withAlpha(color::accentSoft, 0.75f));
    c[ImGuiCol_HeaderActive] = toVec4(color::accentSoft);
    c[ImGuiCol_Separator] = toVec4(color::border);
    c[ImGuiCol_SeparatorHovered] = toVec4(color::borderStrong);
    c[ImGuiCol_SeparatorActive] = toVec4(color::accent);
    c[ImGuiCol_ResizeGrip] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_ResizeGripHovered] = toVec4(color::borderStrong);
    c[ImGuiCol_ResizeGripActive] = toVec4(color::accent);
    c[ImGuiCol_Tab] = toVec4(color::neutralSoft);
    c[ImGuiCol_TabHovered] = toVec4(color::surface);
    c[ImGuiCol_TabSelected] = toVec4(color::surface);
    c[ImGuiCol_TabSelectedOverline] = toVec4(color::accent);
    c[ImGuiCol_TabDimmed] = toVec4(color::neutralSoft);
    c[ImGuiCol_TabDimmedSelected] = toVec4(color::surface);
    c[ImGuiCol_PlotLines] = toVec4(color::accent);
    c[ImGuiCol_PlotHistogram] = toVec4(color::accent);
    c[ImGuiCol_TableHeaderBg] = toVec4(color::surfaceAlt);
    c[ImGuiCol_TableBorderStrong] = toVec4(color::border);
    c[ImGuiCol_TableBorderLight] = toVec4(IM_COL32(237, 241, 246, 255));
    c[ImGuiCol_TableRowBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_TableRowBgAlt] = toVec4(IM_COL32(248, 250, 252, 255));
    c[ImGuiCol_TextSelectedBg] = toVec4(withAlpha(color::accent, 0.25f));
    c[ImGuiCol_DragDropTarget] = toVec4(color::accent);
    c[ImGuiCol_NavCursor] = toVec4(color::accent);
    c[ImGuiCol_ModalWindowDimBg] = ImVec4(0.06f, 0.09f, 0.16f, 0.45f);

    ImGui::GetStyle() = style;
}

ImVec4 toVec4(ImU32 c) { return ImGui::ColorConvertU32ToFloat4(c); }

ImU32 withAlpha(ImU32 c, float alpha) {
    ImVec4 v = toVec4(c);
    v.w *= alpha;
    return ImGui::ColorConvertFloat4ToU32(v);
}

ImU32 mix(ImU32 a, ImU32 b, float t) {
    const ImVec4 x = toVec4(a);
    const ImVec4 y = toVec4(b);
    return ImGui::ColorConvertFloat4ToU32(
        ImVec4(x.x + (y.x - x.x) * t, x.y + (y.y - x.y) * t, x.z + (y.z - x.z) * t, x.w + (y.w - x.w) * t));
}

ImU32 slotColor(int slot) {
    if (slot < 0) {
        return IM_COL32(226, 232, 240, 255);
    }
    return kSlotColors[slot % kSlotColorCount];
}

ImU32 slotTextColor(int slot) {
    if (slot < 0) {
        return color::textMuted;
    }
    return slot % kSlotColorCount == 2 ? IM_COL32(41, 37, 36, 255) : IM_COL32(255, 255, 255, 255);
}

ImU32 slotSoftColor(int slot) { return mix(slotColor(slot), color::surface, 0.86f); }

ImU32 memberColor(int index) {
    static const ImU32 colors[] = {IM_COL32(37, 99, 235, 255), IM_COL32(22, 163, 74, 255),
                                   IM_COL32(217, 119, 6, 255), IM_COL32(147, 51, 234, 255)};
    return colors[static_cast<unsigned>(index) % 4u];
}

} // namespace theme
