// DashboardPage - the overview: key numbers, the colored conflict graph, timetable health and our group.
#include "GraphView.h"
#include "GroupPlanner.h"
#include "Icons.h"
#include "Pages.h"
#include "Theme.h"
#include "Widgets.h"

#include <algorithm>
#include <set>

using theme::px;
namespace col = theme::color;

const char* DashboardPage::subtitle() const { return "The whole exam period at a glance"; }
const char* DashboardPage::icon() const { return ICON_GAUGE_HIGH; }

void DashboardPage::draw(App& app) {
    University& u = app.university();
    const ConflictGraph& g = app.graph();
    const TimetableStatus& st = app.status();
    const GroupPlanner planner(u);
    const bool generated = !u.timetable().empty();

    // ---- key numbers ----
    std::set<std::string> departments;
    for (const Course* c : u.courses().all()) {
        departments.insert(c->department());
    }
    const double perStudent = u.students().empty() ? 0.0
                                                   : static_cast<double>(u.registrations().size()) /
                                                         static_cast<double>(u.students().size());
    struct Kpi {
        const char* icon;
        ImU32 color;
        const char* label;
        std::string value;
        std::string detail;
    };
    const std::vector<Kpi> kpis = {
        {ICON_USERS, col::accent, "Students", std::to_string(u.students().size()),
         ui::format("%d in our group", static_cast<int>(planner.members().size()))},
        {ICON_BOOK, IM_COL32(124, 58, 237, 255), "Courses", std::to_string(u.courses().size()),
         ui::format("%d departments", static_cast<int>(departments.size()))},
        {ICON_CLIPBOARD_LIST, IM_COL32(13, 148, 136, 255), "Registrations", std::to_string(u.registrations().size()),
         ui::format("%.1f courses per student", perStudent)},
        {ICON_FILE_LINES, IM_COL32(217, 119, 6, 255), "Exams", std::to_string(u.exams().size()),
         ui::format("%d scheduled", st.scheduled)},
        {ICON_CIRCLE_NODES, col::danger, "Conflicts", std::to_string(g.edgeCount()),
         ui::format("graph density %.0f%%", g.density() * 100.0)},
        {ICON_CALENDAR_CHECK, col::success, "Time slots", generated ? std::to_string(u.timetable().slotsUsed()) : "-",
         generated ? ui::format("lower bound %d%s", g.lowerBound(),
                                u.timetable().slotsUsed() == g.lowerBound() ? "  ·  optimal" : "")
                   : std::string("not generated yet")},
    };
    const int columns = ImGui::GetContentRegionAvail().x > px(1150) ? 6 : 3;
    const float kw = ui::columnWidth(columns, px(14));
    for (std::size_t i = 0; i < kpis.size(); ++i) {
        if (i % static_cast<std::size_t>(columns) != 0) {
            ImGui::SameLine(0, px(14));
        }
        const Kpi& k = kpis[i];
        ui::kpiCard(k.label, k.icon, k.color, k.label, k.value.c_str(), k.detail.c_str(), kw);
    }
    ImGui::Dummy(ImVec2(0, px(6)));

    // ---- graph (left) + health and group (right) ----
    const float avail = ImGui::GetContentRegionAvail().x;
    const float rightW = std::max(px(330), avail * 0.33f);
    const float leftW = avail - rightW - px(16);

    ImGui::BeginGroup();
    ui::beginCard("##graphcard", leftW, 18.0f);
    ui::sectionTitle(ICON_CIRCLE_NODES "  Conflict graph",
                     "Each circle is an exam and each line means the two exams share a student. "
                     "The fill color is the exam's time slot - connected exams never share a color.");
    std::vector<int> colorOf;
    std::vector<bool> ring;
    const std::set<std::string> ours = [&] {
        std::set<std::string> ids;
        for (const GroupExam& ge : planner.groupExams()) {
            ids.insert(ge.examId);
        }
        return ids;
    }();
    for (int v = 0; v < g.vertexCount(); ++v) {
        colorOf.push_back(u.timetable().slotOf(g.examId(v)));
        ring.push_back(ours.count(g.examId(v)) > 0);
    }
    GraphScene scene;
    scene.graph = &g;
    scene.colorOf = colorOf;
    scene.ring = ring;
    scene.layout = graphview::circleLayout(g, colorOf);
    const int hovered = graphview::draw("##dashgraph", scene, ImVec2(ImGui::GetContentRegionAvail().x, px(470)));
    if (hovered >= 0) {
        common::examTooltip(app, g.examId(hovered), false);
    }
    // legend
    ImGui::PushFont(theme::fonts().caption);
    if (generated) {
        const std::map<int, std::vector<std::string>> bySlot = u.timetable().examsBySlot();
        const float lineWidth = ImGui::GetContentRegionAvail().x;
        float used = 0.0f;
        auto place = [&](float w) {
            if (used > 0.0f && used + px(14) + w <= lineWidth) {
                ImGui::SameLine(0, px(14));
                used += px(14) + w;
            } else {
                used = w;
            }
        };
        for (const auto& entry : bySlot) {
            const std::string text = u.timetable().config().slotInfo(entry.first).shortLabel();
            place(ImGui::CalcTextSize(text.c_str()).x + px(6) + px(11));
            ui::slotSwatch(entry.first, 11.0f);
            ImGui::SameLine(0, px(6));
            ui::textMuted(text.c_str());
        }
        const char* ringText = "thick ring = our group's exam";
        place(ImGui::CalcTextSize(ICON_CIRCLE).x + px(6) + ImGui::CalcTextSize(ringText).x);
        ui::textColored(col::text, ICON_CIRCLE);
        ImGui::SameLine(0, px(6));
        ui::textMuted(ringText);
    } else {
        ui::textMuted("No colors yet - generate the timetable to color the graph.");
    }
    ImGui::PopFont();
    ui::endCard();
    ImGui::EndGroup();

    ImGui::SameLine(0, px(16));
    ImGui::BeginGroup();
    // ---- timetable health ----
    ui::beginCard("##healthcard", rightW, 18.0f);
    ui::sectionTitle(ICON_CALENDAR_CHECK "  Timetable");
    if (!generated) {
        ui::badge(ICON_HOURGLASS_HALF "  Not generated", col::warningSoft, col::warningText);
    } else {
        ui::statusBadge(st.isValid(), "Valid - no clashes", "Needs regenerating");
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    ui::keyValue("Time slots used", generated ? std::to_string(st.slotsUsed).c_str() : "-", 150);
    ui::keyValue("Lower bound", std::to_string(g.lowerBound()).c_str(), 150);
    ui::keyValue("Exam days", generated ? std::to_string(st.daysUsed).c_str() : "-", 150);
    ui::keyValue("Clashes", std::to_string(st.clashes.size()).c_str(), 150);
    ui::keyValue("Two exams in a day", generated ? std::to_string(st.sameDayPairs).c_str() : "-", 150);
    if (generated) {
        ui::keyValue("Strategy", u.timetable().strategy().c_str(), 150);
    }
    ui::separator(6, 8);
    ui::label("Coloring strategy");
    const std::vector<std::string> names = common::strategyNames();
    if (ui::beginCombo("##dashstrategy", names[static_cast<std::size_t>(strategy_)].c_str(), 0.0f)) {
        for (std::size_t i = 0; i < names.size(); ++i) {
            if (ImGui::Selectable(names[i].c_str(), static_cast<int>(i) == strategy_)) {
                strategy_ = static_cast<int>(i);
            }
        }
        ImGui::EndCombo();
    }
    ImGui::Dummy(ImVec2(0, px(2)));
    if (ui::primaryButton(generated ? ICON_ARROWS_ROTATE "  Regenerate timetable" : ICON_WAND_MAGIC_SPARKLES "  Generate timetable",
                          ImVec2(-FLT_MIN, 0))) {
        if (g.empty()) {
            app.notify(ToastKind::Warning, "There are no exams to schedule yet.");
        } else {
            const ConflictGraph graph = g;
            const ColoringResult result =
                Scheduler::run(common::strategyAt(strategy_), graph, app.coloringOptions(u.timetable().config()));
            u.applyColoring(graph, result);
            app.changed(ui::format("Timetable generated with %s: %d time slots (lower bound %d).",
                                   result.strategyName.c_str(), result.colorsUsed, graph.lowerBound()));
        }
    }
    if (ui::button(ICON_CALENDAR_DAYS "  Open the timetable", ui::ButtonKind::Ghost, ImVec2(-FLT_MIN, 0))) {
        app.navigate(PageId::Timetable);
    }
    ui::endCard();

    ImGui::Dummy(ImVec2(0, px(4)));
    // ---- our group ----
    ui::beginCard("##groupcard", rightW, 18.0f);
    ui::sectionTitle(ICON_USER_GROUP "  Our group");
    const std::vector<const Student*> members = planner.members();
    if (members.empty()) {
        ui::textWrappedMuted("No group members yet. Choose them on the Our Group page.");
    } else {
        int index = 0;
        for (const Student* m : members) {
            ui::avatar(ui::initials(m->name()).c_str(), theme::memberColor(index), 34);
            ImGui::SameLine(0, px(10));
            ImGui::BeginGroup();
            ImGui::PushFont(theme::fonts().bodyBold);
            ImGui::TextUnformatted(m->name().c_str());
            ImGui::PopFont();
            ImGui::PushFont(theme::fonts().caption);
            ui::textMuted(ui::format("%s  ·  %d exams", m->id().c_str(),
                                     static_cast<int>(u.examsOfStudent(m->id()).size()))
                              .c_str());
            ImGui::PopFont();
            ImGui::EndGroup();
            ++index;
        }
        ui::separator(4, 6);
        const ConflictGraph& gg = app.groupGraph();
        const Timetable& plan = u.groupTimetable();
        ImGui::PushTextWrapPos(0.0f);
        if (plan.empty()) {
            ui::textMuted(ui::format("%d exams and %d conflicts between us. Our plan is not generated yet.",
                                     gg.vertexCount(), gg.edgeCount())
                              .c_str());
        } else {
            ImGui::TextUnformatted(ui::format("Our %d exams need %d time slots (lower bound %d).", gg.vertexCount(),
                                              plan.slotsUsed(), gg.lowerBound())
                                       .c_str());
            if (plan.slotsUsed() == gg.lowerBound()) {
                ui::badge(ICON_TROPHY "  Optimal plan", col::successSoft, col::successText);
            }
        }
        ImGui::PopTextWrapPos();
    }
    if (ui::button(ICON_ARROW_RIGHT "  Open our group", ui::ButtonKind::Ghost, ImVec2(-FLT_MIN, 0))) {
        app.navigate(PageId::Group);
    }
    ui::endCard();
    ImGui::EndGroup();

    ImGui::Dummy(ImVec2(0, px(6)));
    // ---- the schedule ----
    ui::beginCard("##schedulecard", 0.0f, 18.0f);
    ui::sectionTitle(ICON_CALENDAR_DAYS "  Exam schedule at a glance",
                     "Slots fill the periods of each exam day; hover an exam for details.");
    common::calendar(app, u.timetable(), false, true);
    ui::endCard();
}
