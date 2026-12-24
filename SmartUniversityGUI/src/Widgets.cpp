// Widgets - the reusable building blocks of the GUI.
#include "Widgets.h"

#include "Icons.h"
#include "Theme.h"
#include "misc/cpp/imgui_stdlib.h"

#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <cstring>

using theme::px;
namespace col = theme::color;

namespace ui {

// ===========================================================================
// Text
// ===========================================================================
void textColored(ImU32 color, const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();
}

void textMuted(const char* text) { textColored(col::textMuted, text); }

void textWrappedMuted(const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, col::textMuted);
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextUnformatted(text);
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
}

void textBold(const char* text) {
    ImGui::PushFont(theme::fonts().bodyBold);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
}

void heading(const char* text) {
    ImGui::PushFont(theme::fonts().heading);
    ImGui::TextUnformatted(text);
    ImGui::PopFont();
}

void sectionTitle(const char* title, const char* subtitle) {
    heading(title);
    if (subtitle != nullptr && subtitle[0] != '\0') {
        ImGui::PushFont(theme::fonts().caption);
        textWrappedMuted(subtitle);
        ImGui::PopFont();
    }
    ImGui::Dummy(ImVec2(0, px(2)));
}

void label(const char* text) {
    ImGui::PushFont(theme::fonts().captionBold);
    textColored(col::textMuted, text);
    ImGui::PopFont();
}

// ===========================================================================
// Buttons
// ===========================================================================
float buttonWidth(const char* label) {
    const char* end = std::strstr(label, "##");
    ImGui::PushFont(theme::fonts().bodyBold);
    const float w = ImGui::CalcTextSize(label, end).x;
    ImGui::PopFont();
    return w + px(14) * 2.0f + ImGui::GetStyle().ItemSpacing.x * 0.0f;
}

bool button(const char* label, ButtonKind kind, ImVec2 size) {
    ImU32 bg = col::surface, hover = col::neutralSoft, active = col::border, text = col::text, border = col::borderStrong;
    float borderSize = 1.0f;
    switch (kind) {
    case ButtonKind::Primary:
        bg = col::accent; hover = col::accentHover; active = col::accentActive; text = IM_COL32_WHITE; borderSize = 0.0f;
        break;
    case ButtonKind::Danger:
        bg = col::danger; hover = col::dangerHover; active = col::dangerText; text = IM_COL32_WHITE; borderSize = 0.0f;
        break;
    case ButtonKind::Success:
        bg = col::success; hover = col::successText; active = col::successText; text = IM_COL32_WHITE; borderSize = 0.0f;
        break;
    case ButtonKind::Ghost:
        bg = IM_COL32(0, 0, 0, 0); hover = col::neutralSoft; active = col::border; text = col::accentText;
        borderSize = 0.0f;
        break;
    case ButtonKind::GhostDanger:
        bg = IM_COL32(0, 0, 0, 0); hover = col::dangerSoft; active = col::dangerSoft; text = col::dangerText;
        borderSize = 0.0f;
        break;
    case ButtonKind::Secondary:
        break;
    }
    ImGui::PushStyleColor(ImGuiCol_Button, bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, active);
    ImGui::PushStyleColor(ImGuiCol_Text, text);
    ImGui::PushStyleColor(ImGuiCol_Border, border);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, borderSize);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(14), px(8)));
    ImGui::PushFont(theme::fonts().bodyBold);
    const bool pressed = ImGui::Button(label, size);
    ImGui::PopFont();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(5);
    if (ImGui::IsItemHovered() && !ImGui::IsItemActive()) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    return pressed;
}

bool primaryButton(const char* label, ImVec2 size) { return button(label, ButtonKind::Primary, size); }
bool dangerButton(const char* label, ImVec2 size) { return button(label, ButtonKind::Danger, size); }

bool iconButton(const char* id, const char* icon, const char* tooltip, ImU32 color) {
    ImGui::PushID(id);
    const float side = ImGui::GetFrameHeight();
    const bool pressed = ImGui::InvisibleButton("##icon", ImVec2(side, side));
    const bool hovered = ImGui::IsItemHovered();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 a = ImGui::GetItemRectMin();
    const ImVec2 b = ImGui::GetItemRectMax();
    if (hovered) {
        dl->AddRectFilled(a, b, ImGui::IsItemActive() ? col::border : col::neutralSoft, px(6));
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    const ImVec2 ts = ImGui::CalcTextSize(icon);
    dl->AddText(ImVec2(a.x + (side - ts.x) * 0.5f, a.y + (side - ts.y) * 0.5f),
                color != 0 ? color : (hovered ? col::text : col::textMuted), icon);
    if (hovered && tooltip != nullptr && tooltip[0] != '\0') {
        ImGui::SetTooltip("%s", tooltip);
    }
    ImGui::PopID();
    return pressed;
}

void sameLineTop(float y, float spacing) {
    ImGui::SameLine(0, spacing);
    ImGui::SetCursorPosY(y);
}

bool beginCombo(const char* id, const char* preview, float width, int flags) {
    ImGui::PushStyleColor(ImGuiCol_Border, col::borderStrong);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(10), px(8)));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = width > 0.0f ? width : ImGui::GetContentRegionAvail().x;
    const float h = ImGui::GetFrameHeight();
    ImGui::SetNextItemWidth(w);
    const bool open = ImGui::BeginCombo(id, preview, flags | ImGuiComboFlags_NoArrowButton);
    ImGui::PushFont(theme::fonts().caption);
    const ImVec2 ts = ImGui::CalcTextSize(ICON_CHEVRON_DOWN);
    dl->AddText(ImVec2(p.x + w - ts.x - px(12), p.y + (h - ts.y) * 0.5f), col::textMuted, ICON_CHEVRON_DOWN);
    ImGui::PopFont();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    return open;
}

void rightAlign(float totalWidth) {
    const float avail = ImGui::GetContentRegionAvail().x;
    if (avail > totalWidth) {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + avail - totalWidth);
    }
}

// ===========================================================================
// Cards
// ===========================================================================
void beginCard(const char* id, float width, float padding, ImU32 background) {
    // Soft shadow first, sized from the previous frame, so it is guaranteed to sit under the card.
    const ImGuiID key = ImGui::GetID(id);
    ImGuiStorage* storage = ImGui::GetStateStorage();
    const float lastHeight = storage->GetFloat(key, 0.0f);
    const float w = width > 0.0f ? width : ImGui::GetContentRegionAvail().x;
    if (lastHeight > 0.0f) {
        const ImVec2 a = ImGui::GetCursorScreenPos();
        const ImVec2 b(a.x + w, a.y + lastHeight);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(ImVec2(a.x, a.y + px(2)), ImVec2(b.x, b.y + px(2)), IM_COL32(15, 23, 42, 12), px(12));
        dl->AddRectFilled(ImVec2(a.x + px(2), a.y + px(5)), ImVec2(b.x - px(2), b.y + px(5)), IM_COL32(15, 23, 42, 7), px(12));
    }
    ImGui::PushStyleColor(ImGuiCol_ChildBg, background != 0 ? background : col::surface);
    ImGui::PushStyleColor(ImGuiCol_Border, col::border);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(padding), px(padding)));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, px(12));
    ImGui::BeginChild(id, ImVec2(width, 0.0f),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

void endCard() {
    ImGui::EndChild();
    // remember the height for next frame's shadow (the child's ID is the last item)
    ImGui::GetStateStorage()->SetFloat(ImGui::GetItemID(), ImGui::GetItemRectSize().y);
}

float columnWidth(int columns, float spacing) {
    const float gap = spacing >= 0.0f ? spacing : ImGui::GetStyle().ItemSpacing.x;
    const float avail = ImGui::GetContentRegionAvail().x;
    return std::max(px(40), (avail - gap * static_cast<float>(columns - 1)) / static_cast<float>(columns));
}

// ===========================================================================
// Decorations
// ===========================================================================
void badge(const char* text, ImU32 background, ImU32 foreground, bool bold) {
    ImGui::PushFont(bold ? theme::fonts().captionBold : theme::fonts().caption);
    const ImVec2 ts = ImGui::CalcTextSize(text);
    const ImVec2 pad(px(8), px(3));
    const ImVec2 size(ts.x + pad.x * 2.0f, ts.y + pad.y * 2.0f);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    // vertically center on the current line
    const float lineH = std::max(ImGui::GetTextLineHeight(), size.y);
    ImGui::Dummy(ImVec2(size.x, lineH));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float y = p.y + (lineH - size.y) * 0.5f;
    dl->AddRectFilled(ImVec2(p.x, y), ImVec2(p.x + size.x, y + size.y), background, size.y * 0.5f);
    dl->AddText(ImVec2(p.x + pad.x, y + pad.y), foreground, text);
    ImGui::PopFont();
}

void statusBadge(bool ok, const char* okText, const char* badText) {
    const std::string t = std::string(ok ? ICON_CIRCLE_CHECK : ICON_CIRCLE_EXCLAMATION) + "  " + (ok ? okText : badText);
    badge(t.c_str(), ok ? col::successSoft : col::dangerSoft, ok ? col::successText : col::dangerText);
}

void slotChip(int slot, const char* text, bool compact) {
    char buf[24];
    if (text == nullptr) {
        if (slot >= 0) {
            std::snprintf(buf, sizeof buf, "S%d", slot + 1);
        } else {
            std::snprintf(buf, sizeof buf, "-");
        }
        text = buf;
    }
    ImGui::PushFont(compact ? theme::fonts().captionBold : theme::fonts().bodyBold);
    const ImVec2 ts = ImGui::CalcTextSize(text);
    const ImVec2 pad(px(compact ? 7.0f : 9.0f), px(compact ? 2.0f : 3.0f));
    const ImVec2 size(ts.x + pad.x * 2.0f, ts.y + pad.y * 2.0f);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float lineH = std::max(ImGui::GetTextLineHeight(), size.y);
    ImGui::Dummy(ImVec2(size.x, lineH));
    const float y = p.y + (lineH - size.y) * 0.5f;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(ImVec2(p.x, y), ImVec2(p.x + size.x, y + size.y), theme::slotColor(slot), px(6));
    dl->AddText(ImVec2(p.x + pad.x, y + pad.y), theme::slotTextColor(slot), text);
    ImGui::PopFont();
}

void slotSwatch(int slot, float size) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float s = px(size);
    const float lineH = ImGui::GetTextLineHeight();
    ImGui::Dummy(ImVec2(s, lineH));
    const float y = p.y + (lineH - s) * 0.5f;
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(p.x, y), ImVec2(p.x + s, y + s), theme::slotColor(slot), px(3));
}

void hatchedChip(const char* text) {
    ImGui::PushFont(theme::fonts().captionBold);
    const ImVec2 ts = ImGui::CalcTextSize(text);
    const ImVec2 pad(px(7), px(2));
    const ImVec2 size(ts.x + pad.x * 2.0f, ts.y + pad.y * 2.0f);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float lineH = std::max(ImGui::GetTextLineHeight(), size.y);
    ImGui::Dummy(ImVec2(size.x, lineH));
    const float y = p.y + (lineH - size.y) * 0.5f;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 a(p.x, y), b(p.x + size.x, y + size.y);
    dl->AddRectFilled(a, b, col::dangerSoft, px(6));
    dl->PushClipRect(a, b, true);
    for (float x = a.x - size.y; x < b.x; x += px(6)) {
        dl->AddLine(ImVec2(x, b.y), ImVec2(x + size.y, a.y), theme::withAlpha(col::danger, 0.22f), px(1.5f));
    }
    dl->PopClipRect();
    dl->AddRect(a, b, theme::withAlpha(col::danger, 0.45f), px(6));
    dl->AddText(ImVec2(a.x + pad.x, a.y + pad.y), col::dangerText, text);
    ImGui::PopFont();
}

void avatar(const char* initialsText, ImU32 color, float diameter) {
    const float d = px(diameter);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(d, d));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 c(p.x + d * 0.5f, p.y + d * 0.5f);
    dl->AddCircleFilled(c, d * 0.5f, color, 32);
    ImGui::PushFont(diameter >= 40.0f ? theme::fonts().heading : theme::fonts().bodyBold);
    const ImVec2 ts = ImGui::CalcTextSize(initialsText);
    dl->AddText(ImVec2(c.x - ts.x * 0.5f, c.y - ts.y * 0.5f), IM_COL32_WHITE, initialsText);
    ImGui::PopFont();
}

void dot(ImU32 color, float radius) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float r = px(radius);
    const float lineH = ImGui::GetTextLineHeight();
    ImGui::Dummy(ImVec2(r * 2.0f, lineH));
    ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(p.x + r, p.y + lineH * 0.5f), r, color, 16);
}

void separator(float spacingBefore, float spacingAfter) {
    ImGui::Dummy(ImVec2(0, px(spacingBefore)));
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    ImGui::GetWindowDrawList()->AddLine(p, ImVec2(p.x + w, p.y), col::border, 1.0f);
    ImGui::Dummy(ImVec2(0, px(spacingAfter)));
}

void helpMarker(const char* text) {
    ImGui::PushStyleColor(ImGuiCol_Text, col::textFaint);
    ImGui::TextUnformatted(ICON_CIRCLE_INFO);
    ImGui::PopStyleColor();
    if (ImGui::BeginItemTooltip()) {
        ImGui::PushTextWrapPos(px(380));
        ImGui::TextUnformatted(text);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

void progressBar(float fraction, ImU32 color, float height, float width) {
    const float w = width > 0.0f ? width : ImGui::GetContentRegionAvail().x;
    const float h = px(height);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(w, h));
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), col::neutralSoft, h * 0.5f);
    const float f = std::clamp(fraction, 0.0f, 1.0f);
    if (f > 0.0f) {
        dl->AddRectFilled(p, ImVec2(p.x + std::max(h, w * f), p.y + h), color, h * 0.5f);
    }
}

// ===========================================================================
// Composite widgets
// ===========================================================================
void kpiCard(const char* id, const char* icon, ImU32 iconColor, const char* labelText, const char* value,
             const char* detail, float width) {
    beginCard(id, width, 16.0f);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float d = px(38);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    dl->AddRectFilled(p, ImVec2(p.x + d, p.y + d), theme::mix(iconColor, col::surface, 0.86f), px(9));
    ImGui::PushFont(theme::fonts().heading);
    const ImVec2 is = ImGui::CalcTextSize(icon);
    dl->AddText(ImVec2(p.x + (d - is.x) * 0.5f, p.y + (d - is.y) * 0.5f), iconColor, icon);
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(d, d));
    ImGui::SameLine(0, px(12));
    ImGui::BeginGroup();
    ImGui::PushFont(theme::fonts().caption);
    textMuted(labelText);
    ImGui::PopFont();
    ImGui::PushFont(theme::fonts().number);
    ImGui::TextUnformatted(value);
    ImGui::PopFont();
    ImGui::EndGroup();
    if (detail != nullptr && detail[0] != '\0') {
        ImGui::PushFont(theme::fonts().caption);
        ImGui::PushTextWrapPos(0.0f);
        textMuted(detail);
        ImGui::PopTextWrapPos();
        ImGui::PopFont();
    }
    endCard();
}

bool searchBox(const char* id, std::string& value, const char* hint, float width) {
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(34), px(8)));
    ImGui::PushStyleColor(ImGuiCol_Border, col::borderStrong);
    ImGui::SetNextItemWidth(width);
    const bool changed = ImGui::InputTextWithHint(id, hint, &value);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    const ImVec2 a = ImGui::GetItemRectMin();
    const ImVec2 b = ImGui::GetItemRectMax();
    const ImVec2 ts = ImGui::CalcTextSize(ICON_MAGNIFYING_GLASS);
    ImGui::GetWindowDrawList()->AddText(ImVec2(a.x + px(12), a.y + (b.y - a.y - ts.y) * 0.5f), col::textFaint,
                                        ICON_MAGNIFYING_GLASS);
    return changed;
}

bool segmented(const char* id, const std::vector<std::string>& items, int& current) {
    ImGui::PushID(id);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImGui::PushFont(theme::fonts().bodyBold);
    const float padX = px(14);
    const float h = ImGui::GetFrameHeight() + px(2);
    float total = px(4);
    std::vector<float> widths;
    for (const std::string& item : items) {
        widths.push_back(ImGui::CalcTextSize(item.c_str()).x + padX * 2.0f);
        total += widths.back();
    }
    const ImVec2 p = ImGui::GetCursorScreenPos();
    dl->AddRectFilled(p, ImVec2(p.x + total + px(4), p.y + h + px(4)), col::neutralSoft, px(9));
    dl->AddRect(p, ImVec2(p.x + total + px(4), p.y + h + px(4)), col::border, px(9));
    bool changed = false;
    float x = p.x + px(2);
    for (std::size_t i = 0; i < items.size(); ++i) {
        ImGui::SetCursorScreenPos(ImVec2(x, p.y + px(2)));
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::InvisibleButton("##seg", ImVec2(widths[i], h))) {
            if (current != static_cast<int>(i)) {
                current = static_cast<int>(i);
                changed = true;
            }
        }
        const bool hovered = ImGui::IsItemHovered();
        if (hovered) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        }
        ImGui::PopID();
        const bool selected = current == static_cast<int>(i);
        const ImVec2 a(x, p.y + px(2));
        const ImVec2 b(x + widths[i], p.y + px(2) + h);
        if (selected) {
            dl->AddRectFilled(ImVec2(a.x, a.y + px(1)), ImVec2(b.x, b.y + px(1)), IM_COL32(15, 23, 42, 18), px(7));
            dl->AddRectFilled(a, b, col::surface, px(7));
        } else if (hovered) {
            dl->AddRectFilled(a, b, theme::withAlpha(col::surface, 0.55f), px(7));
        }
        const ImVec2 ts = ImGui::CalcTextSize(items[i].c_str());
        dl->AddText(ImVec2(a.x + (widths[i] - ts.x) * 0.5f, a.y + (h - ts.y) * 0.5f),
                    selected ? col::text : col::textMuted, items[i].c_str());
        x += widths[i];
    }
    ImGui::PopFont();
    ImGui::SetCursorScreenPos(p);
    ImGui::Dummy(ImVec2(total + px(4), h + px(4)));
    ImGui::PopID();
    return changed;
}

void emptyState(const char* icon, const char* title, const char* message) {
    const float w = ImGui::GetContentRegionAvail().x;
    ImGui::Dummy(ImVec2(0, px(18)));
    ImGui::PushFont(theme::fonts().title);
    const ImVec2 is = ImGui::CalcTextSize(icon);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (w - is.x) * 0.5f);
    textColored(col::textFaint, icon);
    ImGui::PopFont();
    ImGui::PushFont(theme::fonts().bodyBold);
    const ImVec2 ts = ImGui::CalcTextSize(title);
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (w - ts.x) * 0.5f);
    ImGui::TextUnformatted(title);
    ImGui::PopFont();
    if (message != nullptr && message[0] != '\0') {
        ImGui::PushFont(theme::fonts().caption);
        const ImVec2 ms = ImGui::CalcTextSize(message);
        if (ms.x < w) {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (w - ms.x) * 0.5f);
        }
        textWrappedMuted(message);
        ImGui::PopFont();
    }
    ImGui::Dummy(ImVec2(0, px(18)));
}

void keyValue(const char* key, const char* value, float keyWidth) {
    const float x = ImGui::GetCursorPosX();
    textMuted(key);
    ImGui::SameLine(x + px(keyWidth));
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextUnformatted(value);
    ImGui::PopTextWrapPos();
}

void callout(const char* icon, ImU32 color, ImU32 background, const char* text) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, background);
    ImGui::PushStyleColor(ImGuiCol_Border, theme::mix(background, color, 0.25f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(14), px(10)));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, px(10));
    ImGui::BeginChild(ImGui::GetID(text), ImVec2(0, 0),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
    textColored(color, icon);
    ImGui::SameLine(0, px(10));
    ImGui::PushStyleColor(ImGuiCol_Text, theme::mix(color, col::text, 0.35f));
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextUnformatted(text);
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
    ImGui::EndChild();
}

// ===========================================================================
// Form fields
// ===========================================================================
namespace {
void pushFieldStyle() {
    ImGui::PushStyleColor(ImGuiCol_Border, col::borderStrong);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(10), px(8)));
}
void popFieldStyle() {
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}
} // namespace

bool fieldText(const char* labelText, const char* id, std::string& value, const char* hint, float width) {
    label(labelText);
    pushFieldStyle();
    ImGui::SetNextItemWidth(width > 0.0f ? width : -FLT_MIN);
    const bool changed = ImGui::InputTextWithHint(id, hint, &value);
    popFieldStyle();
    return changed;
}

bool fieldInt(const char* labelText, const char* id, int& value, int minValue, int maxValue, float width) {
    label(labelText);
    pushFieldStyle();
    ImGui::SetNextItemWidth(width > 0.0f ? width : -FLT_MIN);
    const bool changed = ImGui::InputInt(id, &value, 1, 10);
    popFieldStyle();
    value = std::clamp(value, minValue, maxValue);
    return changed;
}

bool fieldCombo(const char* labelText, const char* id, int& current, const std::vector<std::string>& items,
                float width) {
    label(labelText);
    bool changed = false;
    const char* preview = current >= 0 && current < static_cast<int>(items.size()) ? items[current].c_str() : "";
    if (beginCombo(id, preview, width)) {
        for (std::size_t i = 0; i < items.size(); ++i) {
            const bool selected = static_cast<int>(i) == current;
            if (ImGui::Selectable(items[i].c_str(), selected)) {
                current = static_cast<int>(i);
                changed = true;
            }
            if (selected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }
    return changed;
}

void fieldError(const std::string& error) {
    if (error.empty()) {
        return;
    }
    ImGui::Dummy(ImVec2(0, px(2)));
    callout(ICON_CIRCLE_EXCLAMATION, col::danger, col::dangerSoft, error.c_str());
}

// ===========================================================================
// Tables
// ===========================================================================
void tableHeaderRow() {
    ImGui::TableNextRow(ImGuiTableRowFlags_Headers, ImGui::GetFrameHeight());
    ImGui::PushFont(theme::fonts().captionBold);
    ImGui::PushStyleColor(ImGuiCol_Text, col::textMuted);
    const int columns = ImGui::TableGetColumnCount();
    for (int c = 0; c < columns; ++c) {
        if (!ImGui::TableSetColumnIndex(c)) {
            continue;
        }
        ImGui::AlignTextToFramePadding();
        ImGui::TableHeader(ImGui::TableGetColumnName(c));
    }
    ImGui::PopStyleColor();
    ImGui::PopFont();
}

void centerY(float itemHeight) {
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + std::max(0.0f, (ImGui::GetFrameHeight() - itemHeight) * 0.5f));
}

float rowHeight() { return ImGui::GetFrameHeight() + ImGui::GetStyle().CellPadding.y * 2.0f; }

// ===========================================================================
// Helpers
// ===========================================================================
std::string format(const char* fmt, ...) {
    char buffer[1024];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(buffer, sizeof buffer, fmt, args);
    va_end(args);
    return buffer;
}

std::string initials(const std::string& name) {
    std::string out;
    bool start = true;
    for (char c : name) {
        if (c == ' ') {
            start = true;
        } else if (start) {
            out += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            start = false;
            if (out.size() == 2) {
                break;
            }
        }
    }
    return out.empty() ? "?" : out;
}

std::string firstName(const std::string& name) {
    const std::size_t space = name.find(' ');
    return space == std::string::npos ? name : name.substr(0, space);
}

} // namespace ui
