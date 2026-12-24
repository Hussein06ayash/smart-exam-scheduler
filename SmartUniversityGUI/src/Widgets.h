#pragma once
// ---------------------------------------------------------------------------
// Widgets - small reusable building blocks drawn on top of Dear ImGui:
// buttons in the app's style, cards, badges, slot chips, KPI tiles, search
// boxes, form fields and empty states. Pages are assembled from these, so the
// whole application looks consistent.
// ---------------------------------------------------------------------------
#include "imgui.h"

#include <string>
#include <vector>

namespace ui {

// ---- text ----
void textColored(ImU32 color, const char* text);
void textMuted(const char* text);
void textWrappedMuted(const char* text);
void textBold(const char* text);
void heading(const char* text);
void sectionTitle(const char* title, const char* subtitle = nullptr);
void label(const char* text); // small uppercase-ish caption above a field

// ---- buttons ----
enum class ButtonKind { Primary, Secondary, Danger, Ghost, GhostDanger, Success };
bool button(const char* label, ButtonKind kind = ButtonKind::Secondary, ImVec2 size = ImVec2(0, 0));
bool primaryButton(const char* label, ImVec2 size = ImVec2(0, 0));
bool dangerButton(const char* label, ImVec2 size = ImVec2(0, 0));
bool iconButton(const char* id, const char* icon, const char* tooltip, ImU32 color = 0);
float buttonWidth(const char* label);
void rightAlign(float totalWidth); // moves the cursor so the next items end at the right edge
// Same line, but top-aligned with an item that started at local y (for side-by-side form fields).
void sameLineTop(float y, float spacing);
// A combo box with a light chevron instead of the default heavy arrow.
bool beginCombo(const char* id, const char* preview, float width, int flags = 0);

// ---- containers ----
// A white rounded card whose height follows its content. Cards can be nested.
void beginCard(const char* id, float width = 0.0f, float padding = 18.0f, ImU32 background = 0);
void endCard();
// Splits the remaining width into equal columns; returns the width of one column.
float columnWidth(int columns, float spacing = -1.0f);

// ---- decorations ----
void badge(const char* text, ImU32 background, ImU32 foreground, bool bold = true);
void statusBadge(bool ok, const char* okText, const char* badText);
void slotChip(int slot, const char* text = nullptr, bool compact = false);
void slotSwatch(int slot, float size = 12.0f);
void hatchedChip(const char* text); // a blocked slot in the step-by-step table
void avatar(const char* initials, ImU32 color, float diameter);
void dot(ImU32 color, float radius = 4.0f);
void separator(float spacingBefore = 6.0f, float spacingAfter = 6.0f);
void helpMarker(const char* text);
void progressBar(float fraction, ImU32 color, float height = 8.0f, float width = 0.0f);

// ---- composite widgets ----
void kpiCard(const char* id, const char* icon, ImU32 iconColor, const char* label, const char* value,
             const char* detail, float width);
bool searchBox(const char* id, std::string& value, const char* hint, float width);
bool segmented(const char* id, const std::vector<std::string>& items, int& current);
void emptyState(const char* icon, const char* title, const char* message);
void keyValue(const char* key, const char* value, float keyWidth = 170.0f);
void callout(const char* icon, ImU32 color, ImU32 background, const char* text);

// ---- form fields (label above the input) ----
bool fieldText(const char* label, const char* id, std::string& value, const char* hint = "", float width = 0.0f);
bool fieldInt(const char* label, const char* id, int& value, int minValue, int maxValue, float width = 0.0f);
bool fieldCombo(const char* label, const char* id, int& current, const std::vector<std::string>& items,
                float width = 0.0f);
void fieldError(const std::string& error);

// ---- tables ----
void tableHeaderRow();               // header row in the app's style (sortable headers keep working)
void centerY(float itemHeight);      // vertically centers the next item in a frame-height table row
float rowHeight();                   // standard row height for data tables

// ---- helpers ----
std::string format(const char* fmt, ...) IM_FMTARGS(1);
std::string initials(const std::string& name);
std::string firstName(const std::string& name);

} // namespace ui
