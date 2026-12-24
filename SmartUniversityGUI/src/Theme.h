#pragma once
// ---------------------------------------------------------------------------
// Theme - the visual identity of the GUI: colors, fonts and spacing.
//
// Every size is written for 100% display scaling and multiplied by the DPI
// scale (theme::px), so the window looks the same on a 1080p laptop at 125%
// and on a 4K monitor at 200%.
// ---------------------------------------------------------------------------
#include "imgui.h"

namespace theme {

// ---- fonts (built by loadFonts) ----
struct FontSet {
    ImFont* body = nullptr;        // 15 px Inter Regular (+ icons)
    ImFont* bodyBold = nullptr;    // 15 px Inter SemiBold (+ icons)
    ImFont* caption = nullptr;     // 13 px Inter Regular (+ icons)
    ImFont* captionBold = nullptr; // 13 px Inter SemiBold (+ icons)
    ImFont* heading = nullptr;     // 19 px Inter SemiBold (+ icons)
    ImFont* title = nullptr;       // 26 px Inter SemiBold
    ImFont* number = nullptr;      // 30 px Inter SemiBold (KPI values)
    ImFont* mono = nullptr;        // 14 px DejaVu Sans Mono
    ImFont* icon = nullptr;        // 17 px icons only (sidebar)
};
const FontSet& fonts();

// Builds the font atlas for the given DPI scale (call before the renderer
// creates its font texture, or rebuild the texture afterwards).
void loadFonts(float dpiScale);
// Applies colors and sizes to ImGui::GetStyle() for the given DPI scale.
void applyStyle(float dpiScale);

float scale();               // current DPI scale
inline float px(float v) { return v * scale(); }

// ---- palette ----
namespace color {
constexpr ImU32 background = IM_COL32(243, 245, 249, 255);
constexpr ImU32 surface = IM_COL32(255, 255, 255, 255);
constexpr ImU32 surfaceAlt = IM_COL32(248, 250, 252, 255);
constexpr ImU32 border = IM_COL32(226, 232, 240, 255);
constexpr ImU32 borderStrong = IM_COL32(203, 213, 225, 255);
constexpr ImU32 text = IM_COL32(15, 23, 42, 255);
constexpr ImU32 textMuted = IM_COL32(100, 116, 139, 255);
constexpr ImU32 textFaint = IM_COL32(148, 163, 184, 255);

constexpr ImU32 sidebar = IM_COL32(15, 23, 42, 255);
constexpr ImU32 sidebarHover = IM_COL32(30, 41, 59, 255);
constexpr ImU32 sidebarActive = IM_COL32(37, 99, 235, 255);
constexpr ImU32 sidebarText = IM_COL32(203, 213, 225, 255);
constexpr ImU32 sidebarMuted = IM_COL32(100, 116, 139, 255);
constexpr ImU32 sidebarCard = IM_COL32(30, 41, 59, 255);

constexpr ImU32 accent = IM_COL32(37, 99, 235, 255);
constexpr ImU32 accentHover = IM_COL32(29, 78, 216, 255);
constexpr ImU32 accentActive = IM_COL32(30, 64, 175, 255);
constexpr ImU32 accentSoft = IM_COL32(219, 234, 254, 255);
constexpr ImU32 accentText = IM_COL32(29, 78, 216, 255);

constexpr ImU32 success = IM_COL32(22, 163, 74, 255);
constexpr ImU32 successSoft = IM_COL32(220, 252, 231, 255);
constexpr ImU32 successText = IM_COL32(21, 128, 61, 255);
constexpr ImU32 warning = IM_COL32(217, 119, 6, 255);
constexpr ImU32 warningSoft = IM_COL32(254, 243, 199, 255);
constexpr ImU32 warningText = IM_COL32(180, 83, 9, 255);
constexpr ImU32 danger = IM_COL32(220, 38, 38, 255);
constexpr ImU32 dangerHover = IM_COL32(185, 28, 28, 255);
constexpr ImU32 dangerSoft = IM_COL32(254, 226, 226, 255);
constexpr ImU32 dangerText = IM_COL32(185, 28, 28, 255);
constexpr ImU32 neutralSoft = IM_COL32(241, 245, 249, 255);
} // namespace color

// One color per time slot (= graph color). Slot 2 (amber) is light, so its
// text is dark; every other slot uses white text.
ImU32 slotColor(int slot);
ImU32 slotTextColor(int slot);
ImU32 slotSoftColor(int slot); // pale tint for backgrounds
ImVec4 toVec4(ImU32 c);
ImU32 withAlpha(ImU32 c, float alpha);
ImU32 mix(ImU32 a, ImU32 b, float t);

// Group members get a fixed color each (avatars, chips).
ImU32 memberColor(int index);

} // namespace theme
