// ConflictsPage - the conflict graph in numbers: pairs, matrix, inspector, student loads, clash check.
#include "Icons.h"
#include "ReportBuilder.h"
#include "Pages.h"
#include "TextUtils.h"
#include "Theme.h"
#include "Widgets.h"

#include <algorithm>
#include <cmath>

using theme::px;
namespace col = theme::color;

namespace {

std::string namesOf(App& app, const std::vector<std::string>& ids, std::size_t maxShown) {
    std::vector<std::string> names;
    for (std::size_t i = 0; i < ids.size() && i < maxShown; ++i) {
        names.push_back(app.studentName(ids[i]));
    }
    std::string out = text::join(names, ", ");
    if (ids.size() > maxShown) {
        out += ui::format("  +%d more", static_cast<int>(ids.size() - maxShown));
    }
    return out;
}

// Text rotated 90 degrees counter-clockwise (reads bottom to top), anchored at its baseline start.
void verticalText(ImDrawList* dl, ImVec2 pos, ImU32 color, const char* text) {
    const int start = dl->VtxBuffer.Size;
    dl->AddText(pos, color, text);
    for (int i = start; i < dl->VtxBuffer.Size; ++i) {
        ImVec2& v = dl->VtxBuffer[i].pos;
        const ImVec2 d(v.x - pos.x, v.y - pos.y);
        v = ImVec2(pos.x + d.y, pos.y - d.x);
    }
}

} // namespace

const char* ConflictsPage::subtitle() const { return "Which exams cannot share a time slot, who causes each conflict, and why we need at least that many slots"; }
const char* ConflictsPage::icon() const { return ICON_CIRCLE_NODES; }

void ConflictsPage::prepareTourView(App& app, int view) {
    tab_ = view == 0 ? 0 : (view == 1 ? 1 : 2);
    const ConflictGraph& g = app.graph();
    const int v = g.indexOf("EX-COE418");
    inspect_ = v >= 0 ? v : 0;
}

void ConflictsPage::draw(App& app) {
    University& u = app.university();
    const ConflictGraph& g = app.graph();
    if (g.empty()) {
        ui::beginCard("##noexams", 0.0f);
        ui::emptyState(ICON_CIRCLE_NODES, "No exams yet", "Add courses and exams - the conflict graph is built from them.");
        ui::endCard();
        return;
    }

    // ---- numbers ----
    struct Kpi {
        const char* icon;
        ImU32 color;
        const char* label;
        std::string value;
        std::string detail;
    };
    const std::vector<Kpi> kpis = {
        {ICON_FILE_LINES, IM_COL32(217, 119, 6, 255), "Exams (vertices)", std::to_string(g.vertexCount()), "one circle per exam"},
        {ICON_CIRCLE_NODES, col::danger, "Conflicts (edges)", std::to_string(g.edgeCount()), "pairs sharing a student"},
        {ICON_CHART_PIE, IM_COL32(124, 58, 237, 255), "Density", ui::format("%.0f%%", g.density() * 100.0),
         "of all possible pairs"},
        {ICON_DIAGRAM_PROJECT, IM_COL32(13, 148, 136, 255), "Max degree", std::to_string(g.maxDegree()),
         "most conflicts of one exam"},
        {ICON_FLAG_CHECKERED, col::success, "Lower bound", std::to_string(g.lowerBound()), "no timetable can use fewer slots"},
        {ICON_CHART_COLUMN, col::accent, "Upper bound", std::to_string(g.upperBound()), "greedy never needs more"},
    };
    const int columns = ImGui::GetContentRegionAvail().x > px(1150) ? 6 : 3;
    const float kw = ui::columnWidth(columns, px(14));
    for (std::size_t i = 0; i < kpis.size(); ++i) {
        if (i % static_cast<std::size_t>(columns) != 0) {
            ImGui::SameLine(0, px(14));
        }
        ui::kpiCard(kpis[i].label, kpis[i].icon, kpis[i].color, kpis[i].label, kpis[i].value.c_str(),
                    kpis[i].detail.c_str(), kw);
    }
    ImGui::Dummy(ImVec2(0, px(4)));

    // ---- why the lower bound ----
    const std::vector<int> clique = g.greedyClique();
    std::vector<std::string> cliqueCodes;
    for (int v : clique) {
        cliqueCodes.push_back(g.label(v).substr(0, g.label(v).find(' ')));
    }
    const std::string why = ui::format(
        "Why at least %d slots?  These %d exams all conflict with each other: %s - each needs its own slot.  "
        "The busiest student (%s) sits %d exams.  A greedy coloring never needs more than max degree + 1 = %d slots.",
        g.lowerBound(), static_cast<int>(clique.size()), text::join(cliqueCodes, ", ").c_str(),
        app.studentName(g.busiestStudent()).c_str(), g.largestStudentLoad(), g.upperBound());
    ui::callout(ICON_LIGHTBULB, col::accent, col::accentSoft, why.c_str());
    ImGui::Dummy(ImVec2(0, px(4)));

    // ---- tabs + export ----
    ui::segmented("##conflicttabs", {"Conflicting pairs", "Conflict matrix", "Exam inspector", "Student loads", "Timetable check"},
                  tab_);
    ImGui::SameLine();
    const char* exportLabel = ICON_FILE_EXPORT "  Export report";
    ui::rightAlign(ui::buttonWidth(exportLabel));
    if (ui::button(exportLabel)) {
        if (app.readOnly()) {
            app.notify(ToastKind::Info, "Read-only mode: the report was not written.");
        } else {
            try {
                app.store().writeText("conflict_report.txt", ReportBuilder::fullConflictReport(u));
                const std::string path = app.store().absoluteDirectory() + "/conflict_report.txt";
                app.notify(ToastKind::Success, "Conflict report saved to " + path);
                if (App::openWithSystem) {
                    App::openWithSystem(path);
                }
            } catch (const std::exception& error) {
                app.notify(ToastKind::Error, std::string("Could not write the report: ") + error.what());
            }
        }
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    switch (tab_) {
    case 1: drawMatrix(app); break;
    case 2: drawInspector(app); break;
    case 3: drawLoads(app); break;
    case 4: drawCheck(app); break;
    default: drawPairs(app); break;
    }
}

void ConflictsPage::drawPairs(App& app) {
    const ConflictGraph& g = app.graph();
    ui::beginCard("##pairs", 0.0f, 16.0f);
    ui::sectionTitle(ICON_CIRCLE_NODES "  Every conflicting pair",
                     "Two exams conflict when at least one student is registered in both courses. Sorted by how many students they share.");
    ui::searchBox("##pairsearch", search_, "Filter by exam or student", px(320));
    ImGui::Dummy(ImVec2(0, px(2)));
    struct Row {
        int u, v;
        const std::vector<std::string>* students;
    };
    std::vector<Row> rows;
    int maxShared = 1;
    for (const auto& e : g.edges()) {
        const std::vector<std::string>& s = g.sharedStudents(e.first, e.second);
        maxShared = std::max(maxShared, static_cast<int>(s.size()));
        rows.push_back({e.first, e.second, &s});
    }
    std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.students->size() > b.students->size(); });
    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_PadOuterX;
    if (ImGui::BeginTable("##pairtable", 4, flags, ImVec2(0, px(520)))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Exam A", ImGuiTableColumnFlags_WidthStretch, 1.6f);
        ImGui::TableSetupColumn("Exam B", ImGuiTableColumnFlags_WidthStretch, 1.6f);
        ImGui::TableSetupColumn("Shared students", ImGuiTableColumnFlags_WidthStretch, 1.2f);
        ImGui::TableSetupColumn("Who", ImGuiTableColumnFlags_WidthStretch, 3.0f);
        ui::tableHeaderRow();
        for (const Row& r : rows) {
            const std::string who = namesOf(app, *r.students, 4);
            if (!search_.empty() && !text::containsIgnoreCase(g.label(r.u), search_) &&
                !text::containsIgnoreCase(g.label(r.v), search_) && !text::containsIgnoreCase(who, search_)) {
                continue;
            }
            ImGui::TableNextRow(ImGuiTableRowFlags_None, ui::rowHeight());
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ui::textBold(g.label(r.u).c_str());
            ImGui::TableSetColumnIndex(1);
            ImGui::AlignTextToFramePadding();
            ui::textBold(g.label(r.v).c_str());
            ImGui::TableSetColumnIndex(2);
            ImGui::AlignTextToFramePadding();
            ImGui::Text("%d", static_cast<int>(r.students->size()));
            ImGui::SameLine(0, px(10));
            ui::centerY(px(8));
            ui::progressBar(static_cast<float>(r.students->size()) / static_cast<float>(maxShared), col::danger, 8.0f,
                            ImGui::GetContentRegionAvail().x - px(6));
            ImGui::TableSetColumnIndex(3);
            ImGui::AlignTextToFramePadding();
            ui::textMuted(who.c_str());
        }
        ImGui::EndTable();
    }
    ui::endCard();
}

void ConflictsPage::drawMatrix(App& app) {
    const ConflictGraph& g = app.graph();
    const int n = g.vertexCount();
    ui::beginCard("##matrix", 0.0f, 16.0f);
    ui::sectionTitle(ICON_TABLE_CELLS "  Conflict matrix",
                     "Each cell counts the students two exams share. Empty cells are exams that may share a time slot.");
    int maxShared = 1;
    for (const auto& e : g.edges()) {
        maxShared = std::max(maxShared, static_cast<int>(g.sharedStudents(e.first, e.second).size()));
    }
    ImGui::PushFont(theme::fonts().caption);
    float labelW = 0.0f;
    for (int v = 0; v < n; ++v) {
        labelW = std::max(labelW, ImGui::CalcTextSize(g.label(v).substr(0, g.label(v).find(' ')).c_str()).x);
    }
    labelW += px(14);
    const float avail = ImGui::GetContentRegionAvail().x;
    const float cell = std::clamp((avail - labelW - px(10)) / static_cast<float>(std::max(1, n)), px(18), px(40));
    const float headerH = labelW + px(6);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 gridPos(origin.x + labelW, origin.y + headerH);
    const ImVec2 total(labelW + cell * static_cast<float>(n), headerH + cell * static_cast<float>(n));
    ImGui::InvisibleButton("##matrixarea", total);
    const bool hoveredArea = ImGui::IsItemHovered();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    int hr = -1, hc = -1;
    if (hoveredArea) {
        const ImVec2 m = ImGui::GetIO().MousePos;
        if (m.x >= gridPos.x && m.y >= gridPos.y) {
            hc = static_cast<int>((m.x - gridPos.x) / cell);
            hr = static_cast<int>((m.y - gridPos.y) / cell);
            if (hc >= n || hr >= n) {
                hc = hr = -1;
            }
        }
    }
    for (int v = 0; v < n; ++v) {
        const std::string code = g.label(v).substr(0, g.label(v).find(' '));
        const ImVec2 ts = ImGui::CalcTextSize(code.c_str());
        const ImU32 c = (v == hr || v == hc) ? col::text : col::textMuted;
        dl->AddText(ImVec2(gridPos.x - ts.x - px(8), gridPos.y + cell * static_cast<float>(v) + (cell - ts.y) * 0.5f), c,
                    code.c_str());
        verticalText(dl, ImVec2(gridPos.x + cell * static_cast<float>(v) + (cell - ts.y) * 0.5f, gridPos.y - px(6)), c,
                     code.c_str());
    }
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            const ImVec2 a(gridPos.x + cell * static_cast<float>(c), gridPos.y + cell * static_cast<float>(r));
            const ImVec2 b(a.x + cell - px(2), a.y + cell - px(2));
            if (r == c) {
                dl->AddRectFilled(a, b, col::border, px(3));
                continue;
            }
            const int shared = static_cast<int>(g.sharedStudents(r, c).size());
            ImU32 fill = col::surfaceAlt;
            if (shared > 0) {
                const float t = 0.25f + 0.75f * static_cast<float>(shared) / static_cast<float>(maxShared);
                fill = theme::mix(IM_COL32(254, 226, 226, 255), col::danger, t);
            }
            if (r == hr || c == hc) {
                fill = theme::mix(fill, col::accent, 0.18f);
            }
            dl->AddRectFilled(a, b, fill, px(3));
            if (shared > 0 && cell >= px(20)) {
                const std::string t = std::to_string(shared);
                const ImVec2 ts = ImGui::CalcTextSize(t.c_str());
                dl->AddText(ImVec2(a.x + (cell - px(2) - ts.x) * 0.5f, a.y + (cell - px(2) - ts.y) * 0.5f),
                            static_cast<float>(shared) / static_cast<float>(maxShared) > 0.45f ? IM_COL32_WHITE : col::dangerText,
                            t.c_str());
            }
        }
    }
    ImGui::PopFont();
    if (hr >= 0 && hc >= 0 && hr != hc) {
        const std::vector<std::string>& shared = g.sharedStudents(hr, hc);
        ImGui::BeginTooltip();
        ui::textBold((g.label(hr) + "  ×  " + g.label(hc)).c_str());
        ImGui::PushTextWrapPos(px(360));
        if (shared.empty()) {
            ui::textColored(col::successText, "No shared students - these exams may share a slot.");
        } else {
            ImGui::TextUnformatted(ui::format("%d shared student%s:", static_cast<int>(shared.size()), shared.size() == 1 ? "" : "s").c_str());
            ui::textMuted(namesOf(app, shared, 12).c_str());
        }
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
    ui::endCard();
}

void ConflictsPage::drawInspector(App& app) {
    University& u = app.university();
    const ConflictGraph& g = app.graph();
    const int n = g.vertexCount();
    inspect_ = std::clamp(inspect_, 0, n - 1);
    ui::beginCard("##inspector", 0.0f, 16.0f);
    ui::sectionTitle(ICON_MAGNIFYING_GLASS "  Exam inspector", "Pick an exam to see every exam it cannot share a slot with, and who causes it.");
    std::vector<std::string> labels;
    for (int v = 0; v < n; ++v) {
        labels.push_back(g.label(v));
    }
    static std::string filter;
    common::searchableCombo("##inspectpick", inspect_, labels, filter, px(420), "Choose an exam...");
    ImGui::Dummy(ImVec2(0, px(6)));
    const int v = inspect_;
    const int slot = u.timetable().slotOf(g.examId(v));
    ui::slotChip(slot);
    ImGui::SameLine(0, px(10));
    ImGui::BeginGroup();
    ui::heading(g.label(v).c_str());
    ImGui::PushFont(theme::fonts().caption);
    ui::textMuted(ui::format("%s  ·  %d students  ·  conflicts with %d of %d exams  ·  %s", g.examId(v).c_str(),
                             g.enrollment(v), g.degree(v), n - 1, app.slotLabel(slot).c_str())
                      .c_str());
    ImGui::PopFont();
    ImGui::EndGroup();
    ImGui::Dummy(ImVec2(0, px(6)));
    std::vector<int> neighbours(g.neighbours(v).begin(), g.neighbours(v).end());
    std::stable_sort(neighbours.begin(), neighbours.end(), [&](int a, int b) {
        return g.sharedStudents(v, a).size() > g.sharedStudents(v, b).size();
    });
    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp |
                                  ImGuiTableFlags_PadOuterX;
    if (ImGui::BeginTable("##neighbours", 4, flags)) {
        ImGui::TableSetupColumn("Conflicting exam", ImGuiTableColumnFlags_WidthStretch, 2.0f);
        ImGui::TableSetupColumn("Its slot", ImGuiTableColumnFlags_WidthStretch, 1.6f);
        ImGui::TableSetupColumn("Shared", ImGuiTableColumnFlags_WidthFixed, px(70));
        ImGui::TableSetupColumn("Students in both", ImGuiTableColumnFlags_WidthStretch, 3.0f);
        ui::tableHeaderRow();
        for (int w : neighbours) {
            const int ws = u.timetable().slotOf(g.examId(w));
            ImGui::TableNextRow(ImGuiTableRowFlags_None, ui::rowHeight());
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ui::textBold(g.label(w).c_str());
            ImGui::TableSetColumnIndex(1);
            ui::centerY(ImGui::GetTextLineHeight());
            ui::slotChip(ws, nullptr, true);
            ImGui::SameLine(0, px(8));
            ImGui::PushFont(theme::fonts().caption);
            ui::textMuted(ws >= 0 ? app.slotLabel(ws).c_str() : "not scheduled");
            ImGui::PopFont();
            if (ws >= 0 && ws == slot) {
                ImGui::SameLine();
                ui::badge("CLASH", col::dangerSoft, col::dangerText);
            }
            ImGui::TableSetColumnIndex(2);
            ImGui::AlignTextToFramePadding();
            ImGui::Text("%d", static_cast<int>(g.sharedStudents(v, w).size()));
            ImGui::TableSetColumnIndex(3);
            ImGui::AlignTextToFramePadding();
            ui::textMuted(namesOf(app, g.sharedStudents(v, w), 4).c_str());
        }
        ImGui::EndTable();
    }
    if (neighbours.empty()) {
        ui::callout(ICON_CIRCLE_CHECK, col::success, col::successSoft, "This exam conflicts with nothing - it can go in any slot.");
    }
    ui::endCard();
}

void ConflictsPage::drawLoads(App& app) {
    University& u = app.university();
    ui::beginCard("##loads", 0.0f, 16.0f);
    ui::sectionTitle(ICON_USER_GRADUATE "  Student exam loads",
                     "A student with k exams forces k different slots - the busiest student gives a lower bound.");
    std::vector<std::pair<int, const Student*>> rows;
    int maxLoad = 1;
    for (const Student* s : u.students().all()) {
        const int load = static_cast<int>(u.examsOfStudent(s->id()).size());
        maxLoad = std::max(maxLoad, load);
        rows.push_back({load, s});
    }
    std::stable_sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_PadOuterX;
    if (ImGui::BeginTable("##loadtable", 4, flags, ImVec2(0, px(520)))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Student", ImGuiTableColumnFlags_WidthStretch, 1.6f);
        ImGui::TableSetupColumn("Exams", ImGuiTableColumnFlags_WidthStretch, 1.4f);
        ImGui::TableSetupColumn("Their exams", ImGuiTableColumnFlags_WidthStretch, 3.2f);
        ImGui::TableSetupColumn("Days", ImGuiTableColumnFlags_WidthFixed, px(60));
        ui::tableHeaderRow();
        for (const auto& row : rows) {
            const Student* s = row.second;
            std::vector<std::string> codes;
            std::set<int> days;
            for (const Exam* e : u.examsOfStudent(s->id())) {
                codes.push_back(e->courseCode());
                const int slot = u.timetable().slotOf(e->id());
                if (slot >= 0) {
                    days.insert(u.timetable().config().slotInfo(slot).dayIndex);
                }
            }
            ImGui::TableNextRow(ImGuiTableRowFlags_None, ui::rowHeight());
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ui::textBold(s->name().c_str());
            ImGui::SameLine(0, px(6));
            ImGui::PushFont(theme::fonts().caption);
            ui::textMuted(s->id().c_str());
            ImGui::PopFont();
            ImGui::TableSetColumnIndex(1);
            ImGui::AlignTextToFramePadding();
            ImGui::Text("%d", row.first);
            ImGui::SameLine(0, px(10));
            ui::centerY(px(8));
            ui::progressBar(static_cast<float>(row.first) / static_cast<float>(maxLoad), col::accent, 8.0f,
                            ImGui::GetContentRegionAvail().x - px(6));
            ImGui::TableSetColumnIndex(2);
            ImGui::AlignTextToFramePadding();
            ui::textMuted(text::join(codes, ", ").c_str());
            ImGui::TableSetColumnIndex(3);
            ImGui::AlignTextToFramePadding();
            if (days.empty()) {
                ui::textColored(col::textFaint, "-");
            } else {
                ImGui::Text("%d", static_cast<int>(days.size()));
            }
        }
        ImGui::EndTable();
    }
    ui::endCard();
}

void ConflictsPage::drawCheck(App& app) {
    University& u = app.university();
    const TimetableStatus& st = app.status();
    ui::beginCard("##check", 0.0f, 18.0f);
    ui::sectionTitle(ICON_SHIELD_HALVED "  Check the current timetable",
                     "Re-checks the saved timetable against the CURRENT registrations - e.g. after a student adds a course.");
    if (u.timetable().empty()) {
        ui::callout(ICON_HOURGLASS_HALF, col::warning, col::warningSoft, "No timetable has been generated yet.");
        ImGui::Dummy(ImVec2(0, px(6)));
        if (ui::primaryButton(ICON_CALENDAR_DAYS "  Go to the timetable")) {
            app.navigate(PageId::Timetable);
        }
        ui::endCard();
        return;
    }
    ui::statusBadge(st.isValid(), "VALID - conflict-free timetable", "NOT VALID - regenerate the timetable");
    ImGui::Dummy(ImVec2(0, px(6)));
    ui::keyValue("Exams scheduled", ui::format("%d of %d", st.scheduled, st.totalExams).c_str(), 190);
    ui::keyValue("Time slots used", std::to_string(st.slotsUsed).c_str(), 190);
    ui::keyValue("Exam days", std::to_string(st.daysUsed).c_str(), 190);
    ui::keyValue("Hard clashes", std::to_string(st.clashes.size()).c_str(), 190);
    ui::keyValue("Two exams on one day", ui::format("%d (student-pairs, allowed)", st.sameDayPairs).c_str(), 190);
    if (!st.clashes.empty()) {
        ui::separator(8, 8);
        ui::sectionTitle(ICON_TRIANGLE_EXCLAMATION "  Clashes", "Two conflicting exams in the same slot - these students would need to be in two rooms at once.");
        const ConflictGraph& g = app.graph();
        for (const auto& c : st.clashes) {
            const int a = g.indexOf(c.first);
            const int b = g.indexOf(c.second);
            const std::string who = a >= 0 && b >= 0 ? namesOf(app, g.sharedStudents(a, b), 6) : std::string();
            ui::callout(ICON_CIRCLE_EXCLAMATION, col::danger, col::dangerSoft,
                        (u.examLabel(c.first) + "  and  " + u.examLabel(c.second) + "  are both in S" +
                         std::to_string(u.timetable().slotOf(c.first) + 1) + "  -  " + who)
                            .c_str());
        }
    }
    if (!st.unscheduled.empty()) {
        ui::separator(8, 8);
        ui::sectionTitle(ICON_HOURGLASS_HALF "  Not scheduled", "Exams added after the timetable was generated.");
        ui::textMuted(text::join(st.unscheduled, ", ").c_str());
    }
    if (!st.tooLong.empty()) {
        ui::separator(8, 8);
        ui::sectionTitle(ICON_CLOCK "  Longer than their period");
        ui::textMuted(text::join(st.tooLong, ", ").c_str());
    }
    if (!st.isValid()) {
        ImGui::Dummy(ImVec2(0, px(8)));
        if (ui::primaryButton(ICON_ARROWS_ROTATE "  Regenerate now (DSatur)")) {
            const ConflictGraph graph = app.graph();
            const ColoringResult result = Scheduler::run(StrategyId::DSatur, graph, app.coloringOptions(u.timetable().config()));
            u.applyColoring(graph, result);
            app.changed(ui::format("Timetable regenerated: %d slots, no clashes.", result.colorsUsed));
        }
    }
    ui::endCard();
}
