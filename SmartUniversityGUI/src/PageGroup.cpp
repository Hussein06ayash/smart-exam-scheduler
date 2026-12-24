// GroupPage - the personal component: our three members, our real exams, our own plan vs the official one.
#include "DateTime.h"
#include "GraphView.h"
#include "GroupPlanner.h"
#include "Icons.h"
#include "Pages.h"
#include "TextUtils.h"
#include "Theme.h"
#include "Widgets.h"
#include "misc/cpp/imgui_stdlib.h"

#include <algorithm>

using theme::px;
namespace col = theme::color;

namespace {

std::string memberLegend(App& app) {
    std::vector<std::string> parts;
    for (const Student* m : GroupPlanner(app.university()).members()) {
        const std::string first = ui::firstName(m->name());
        parts.push_back(first.substr(0, 1) + " = " + first);
    }
    return text::join(parts, ",  ");
}

} // namespace

const char* GroupPage::subtitle() const { return "Personal component - our real courses and official exam dates, and a timetable built just for us"; }
const char* GroupPage::icon() const { return ICON_USER_GROUP; }

void GroupPage::prepareTourView(App&, int view) { scrollToCompare_ = view == 1; }

void GroupPage::draw(App& app) {
    const GroupPlanner planner(app.university());
    if (!planner.hasMembers()) {
        ui::beginCard("##nogroup", 0.0f);
        ui::emptyState(ICON_USER_GROUP, "No group members yet", "Choose the (up to) three students of your group to start.");
        ImGui::SetCursorPosX((ImGui::GetContentRegionAvail().x - ui::buttonWidth(ICON_USER_PLUS "  Choose members")) * 0.5f);
        if (ui::primaryButton(ICON_USER_PLUS "  Choose members")) {
            membersRequested_ = true;
        }
        ui::endCard();
    } else {
        drawMembers(app);
        ImGui::Dummy(ImVec2(0, px(6)));
        const float avail = ImGui::GetContentRegionAvail().x;
        const float rightW = std::max(px(380), avail * 0.36f);
        ImGui::BeginGroup();
        drawGraph(app);
        ImGui::EndGroup();
        ImGui::SameLine(0, px(16));
        ImGui::BeginGroup();
        ImGui::PushItemWidth(rightW);
        drawPlan(app);
        ImGui::PopItemWidth();
        ImGui::EndGroup();
        ImGui::Dummy(ImVec2(0, px(6)));
        drawExamTable(app);
        ImGui::Dummy(ImVec2(0, px(6)));
        if (scrollToCompare_) {
            ImGui::SetScrollHereY(0.0f);
            scrollToCompare_ = false;
        }
        drawComparison(app);
        ImGui::Dummy(ImVec2(0, px(6)));
        drawPersonal(app);
    }
    drawMembersDialog(app);
    drawExamDialog(app);
}

void GroupPage::drawMembers(App& app) {
    University& u = app.university();
    const GroupPlanner planner(u);
    const std::vector<const Student*> members = planner.members();
    ui::textBold(ICON_USER_GROUP "  Group members");
    ImGui::SameLine();
    const char* changeLabel = ICON_USERS "  Change members";
    const char* addLabel = ICON_PLUS "  Add a real exam";
    ui::rightAlign(ui::buttonWidth(changeLabel) + ui::buttonWidth(addLabel) + px(10));
    if (ui::button(changeLabel)) {
        membersRequested_ = true;
    }
    ImGui::SameLine();
    if (ui::primaryButton(addLabel)) {
        formMember_ = 0;
        formCode_.clear();
        formTitle_.clear();
        formDepartment_.clear();
        formCredits_ = 3;
        formDuration_ = 120;
        formDate_.clear();
        formStart_ = "09:00";
        formEnd_ = "11:00";
        formError_.clear();
        examRequested_ = true;
    }
    ImGui::Dummy(ImVec2(0, px(2)));
    const float w = ui::columnWidth(3, px(14));
    for (std::size_t i = 0; i < members.size(); ++i) {
        if (i > 0) {
            ImGui::SameLine(0, px(14));
        }
        const Student* m = members[i];
        ui::beginCard(ui::format("##member%d", static_cast<int>(i)).c_str(), w, 16.0f);
        ui::avatar(ui::initials(m->name()).c_str(), theme::memberColor(static_cast<int>(i)), 46);
        ImGui::SameLine(0, px(12));
        ImGui::BeginGroup();
        ui::heading(m->name().c_str());
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted(ui::format("%s  ·  %s  ·  Year %d", m->id().c_str(), m->major().c_str(), m->year()).c_str());
        ImGui::PopFont();
        ImGui::EndGroup();
        ImGui::Dummy(ImVec2(0, px(2)));
        const std::vector<const Exam*> exams = u.examsOfStudent(m->id());
        const float lineWidth = ImGui::GetContentRegionAvail().x;
        float used = 0.0f;
        for (const Exam* e : exams) {
            ImGui::PushFont(theme::fonts().captionBold);
            const float bw = ImGui::CalcTextSize(e->courseCode().c_str()).x + px(16);
            ImGui::PopFont();
            if (used > 0.0f && used + px(6) + bw <= lineWidth) {
                ImGui::SameLine(0, px(6));
                used += px(6) + bw;
            } else {
                used = bw;
            }
            ui::badge(e->courseCode().c_str(), theme::mix(theme::memberColor(static_cast<int>(i)), col::surface, 0.88f),
                      theme::mix(theme::memberColor(static_cast<int>(i)), col::text, 0.25f));
        }
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted(ui::format("%d exam%s", static_cast<int>(exams.size()), exams.size() == 1 ? "" : "s").c_str());
        ImGui::PopFont();
        ui::endCard();
    }
}

void GroupPage::drawGraph(App& app) {
    University& u = app.university();
    const ConflictGraph& gg = app.groupGraph();
    const Timetable& plan = u.groupTimetable();
    const float w = ImGui::GetContentRegionAvail().x - std::max(px(380), ImGui::GetContentRegionAvail().x * 0.36f) - px(16);
    ui::beginCard("##groupgraph", w, 18.0f);
    ui::sectionTitle(ICON_CIRCLE_NODES "  Our conflict graph",
                     "Built ONLY from our registrations: a line means one of us sits both exams. Colors come from our plan.");
    std::vector<int> colorOf;
    for (int v = 0; v < gg.vertexCount(); ++v) {
        colorOf.push_back(plan.slotOf(gg.examId(v)));
    }
    GraphScene scene;
    scene.graph = &gg;
    scene.large = true;
    scene.colorOf = colorOf;
    scene.layout = graphview::circleLayout(gg, colorOf);
    for (int v = 0; v < gg.vertexCount(); ++v) {
        scene.captions.push_back(common::memberShortNames(app, u.studentsOfExam(gg.examId(v)), false));
    }
    for (const auto& e : gg.edges()) {
        scene.edgeLabels.push_back(common::memberShortNames(app, gg.sharedStudents(e.first, e.second), true));
    }
    const int hovered = graphview::draw("##groupcanvas", scene, ImVec2(ImGui::GetContentRegionAvail().x, px(440)));
    if (hovered >= 0) {
        common::examTooltip(app, gg.examId(hovered), true);
    }
    ImGui::PushFont(theme::fonts().caption);
    ui::textMuted(("Line labels: " + memberLegend(app) + ".  A red dashed line would be a clash.").c_str());
    // explain the pairs that may share a color
    std::vector<std::string> free;
    for (int a = 0; a < gg.vertexCount(); ++a) {
        for (int b = a + 1; b < gg.vertexCount(); ++b) {
            if (!gg.adjacent(a, b)) {
                free.push_back(graphview::codeOf(gg, a) + " & " + graphview::codeOf(gg, b));
            }
        }
    }
    ImGui::PopFont();
    if (!free.empty()) {
        ImGui::Dummy(ImVec2(0, px(4)));
        ui::callout(ICON_LIGHTBULB, col::accent, col::accentSoft,
                    ("No line between " + text::join(free, ", ") +
                     ": nobody in our group sits both, so they can share a time slot (a color).")
                        .c_str());
    }
    ui::endCard();
}

void GroupPage::drawPlan(App& app) {
    University& u = app.university();
    const GroupPlanner planner(u);
    const ConflictGraph& gg = app.groupGraph();
    const Timetable& plan = u.groupTimetable();
    const float w = ImGui::CalcItemWidth();
    ui::beginCard("##groupplan", w, 18.0f);
    ui::sectionTitle(ICON_WAND_MAGIC_SPARKLES "  Our personalized plan",
                     "Same greedy coloring as the university, on our graph only. It starts on our first official exam day.");
    ui::label("Coloring strategy");
    const std::vector<std::string> names = common::strategyNames();
    if (ui::beginCombo("##groupstrategy", names[static_cast<std::size_t>(strategy_)].c_str(), 0.0f)) {
        for (std::size_t i = 0; i < names.size(); ++i) {
            if (ImGui::Selectable(names[i].c_str(), static_cast<int>(i) == strategy_)) {
                strategy_ = static_cast<int>(i);
            }
        }
        ImGui::EndCombo();
    }
    ImGui::Dummy(ImVec2(0, px(2)));
    const TimetableConfig suggested = planner.suggestedConfig();
    const int available = std::max(1, suggested.periodsPerDay());
    periodsPerDay_ = std::clamp(periodsPerDay_, 1, available);
    ui::label("Exam periods per day in our plan");
    std::vector<std::string> periodItems;
    for (int p = 1; p <= available; ++p) {
        periodItems.push_back(ui::format(p == 1 ? "%d period" : "%d periods", p));
    }
    int periodIndex = periodsPerDay_ - 1;
    if (ui::segmented("##perday", periodItems, periodIndex)) {
        periodsPerDay_ = periodIndex + 1;
    }
    ImGui::PushFont(theme::fonts().caption);
    ui::textWrappedMuted("Fewer periods = fewer exams per day for each of us, but more exam days.");
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, px(4)));
    if (ui::primaryButton(plan.empty() ? ICON_WAND_MAGIC_SPARKLES "  Generate our plan" : ICON_ARROWS_ROTATE "  Regenerate our plan",
                          ImVec2(-FLT_MIN, 0))) {
        if (gg.empty()) {
            app.notify(ToastKind::Warning, "Our group has no exams yet - add a real exam first.");
        } else {
            TimetableConfig config = suggested;
            if (periodsPerDay_ < available) {
                std::vector<Period> kept(config.periods().begin(), config.periods().begin() + periodsPerDay_);
                std::string error;
                config.setPeriods(kept, error);
            }
            const ConflictGraph graph = gg;
            const ColoringResult result = Scheduler::run(common::strategyAt(strategy_), graph, app.coloringOptions(config));
            planner.buildPlan(u.groupTimetable(), graph, result, config);
            app.changed(ui::format("Our plan: %d exams in %d time slots (lower bound %d).", graph.vertexCount(),
                                   result.colorsUsed, graph.lowerBound()));
        }
    }
    ui::separator(10, 10);
    if (plan.empty()) {
        ui::callout(ICON_HOURGLASS_HALF, col::warning, col::warningSoft, "Our plan has not been generated yet (or the data changed since).");
    } else {
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted("OUR GROUP NEEDS");
        ImGui::PopFont();
        ImGui::PushFont(theme::fonts().number);
        ImGui::TextUnformatted(ui::format("%d time slots", plan.slotsUsed()).c_str());
        ImGui::PopFont();
        std::vector<std::string> busiest;
        for (const Student* m : planner.members()) {
            if (static_cast<int>(u.examsOfStudent(m->id()).size()) == gg.largestStudentLoad()) {
                busiest.push_back(ui::firstName(m->name()));
            }
        }
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(ui::format("Lower bound %d: %s %s %d exams, and each of a person's exams needs its own slot.",
                                          gg.lowerBound(), text::join(busiest, ", ").c_str(),
                                          busiest.size() == 1 ? "has" : "each have", gg.largestStudentLoad())
                                   .c_str());
        ImGui::PopTextWrapPos();
        ImGui::Dummy(ImVec2(0, px(2)));
        if (plan.slotsUsed() == gg.lowerBound()) {
            ui::badge(ICON_TROPHY "  Optimal - equals the lower bound", col::successSoft, col::successText);
        } else {
            ui::badge(ICON_LIGHTBULB "  Above the lower bound - try another strategy", col::warningSoft, col::warningText);
        }
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted(ui::format("Generated with %s", plan.strategy().c_str()).c_str());
        ImGui::PopFont();
    }
    ui::separator(10, 10);
    const std::vector<OfficialClash> clashes = planner.officialClashes();
    ui::label("University's official schedule");
    if (clashes.empty()) {
        ui::callout(ICON_CIRCLE_CHECK, col::success, col::successSoft, "No clashes for us: none of us has two official exams at the same time.");
    } else {
        for (const OfficialClash& c : clashes) {
            ui::callout(ICON_TRIANGLE_EXCLAMATION, col::danger, col::dangerSoft,
                        (app.studentName(c.memberId) + " has " + u.examLabel(c.examA) + " and " + u.examLabel(c.examB) +
                         " at the same time.")
                            .c_str());
        }
    }
    ui::endCard();
}

void GroupPage::drawExamTable(App& app) {
    University& u = app.university();
    const GroupPlanner planner(u);
    const Timetable& plan = u.groupTimetable();
    std::vector<GroupExam> exams = planner.groupExams();
    std::stable_sort(exams.begin(), exams.end(), [](const GroupExam& a, const GroupExam& b) {
        if (a.hasOfficial != b.hasOfficial) {
            return a.hasOfficial;
        }
        if (a.official.date != b.official.date) {
            return a.official.date < b.official.date;
        }
        return a.official.startMinutes < b.official.startMinutes;
    });
    ui::beginCard("##groupexams", 0.0f, 16.0f);
    ui::sectionTitle(ICON_FILE_LINES "  Our exams", "Real courses with the dates the university published, next to the slot our plan gives them.");
    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp |
                                  ImGuiTableFlags_PadOuterX;
    if (ImGui::BeginTable("##groupexamtable", 4, flags)) {
        ImGui::TableSetupColumn("Course", ImGuiTableColumnFlags_WidthStretch, 2.4f);
        ImGui::TableSetupColumn("Who sits it", ImGuiTableColumnFlags_WidthStretch, 1.6f);
        ImGui::TableSetupColumn("Official (university)", ImGuiTableColumnFlags_WidthStretch, 1.7f);
        ImGui::TableSetupColumn("Ours (generated)", ImGuiTableColumnFlags_WidthStretch, 2.0f);
        ui::tableHeaderRow();
        const std::vector<const Student*> members = planner.members();
        for (const GroupExam& ge : exams) {
            ImGui::TableNextRow(ImGuiTableRowFlags_None, ui::rowHeight());
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            const Exam* e = u.exams().find(ge.examId);
            ui::textBold(e != nullptr ? e->courseCode().c_str() : ge.examId.c_str());
            ImGui::SameLine(0, px(8));
            ui::textMuted(e != nullptr ? u.courseTitle(e->courseCode()).c_str() : "");
            ImGui::TableSetColumnIndex(1);
            ui::centerY(ImGui::GetTextLineHeight());
            for (std::size_t i = 0; i < members.size(); ++i) {
                if (std::find(ge.memberIds.begin(), ge.memberIds.end(), members[i]->id()) == ge.memberIds.end()) {
                    continue;
                }
                ui::badge(ui::firstName(members[i]->name()).c_str(),
                          theme::mix(theme::memberColor(static_cast<int>(i)), col::surface, 0.86f),
                          theme::mix(theme::memberColor(static_cast<int>(i)), col::text, 0.25f));
                ImGui::SameLine(0, px(4));
            }
            ImGui::TableSetColumnIndex(2);
            ImGui::AlignTextToFramePadding();
            if (ge.hasOfficial) {
                ImGui::TextUnformatted(ge.official.label().c_str());
            } else {
                ui::textColored(col::warningText, "not entered");
            }
            ImGui::TableSetColumnIndex(3);
            const int slot = plan.slotOf(ge.examId);
            ui::centerY(ImGui::GetTextLineHeight());
            ui::slotChip(slot, nullptr, true);
            ImGui::SameLine(0, px(8));
            ImGui::PushFont(theme::fonts().caption);
            ui::textMuted(slot >= 0 ? app.groupSlotLabel(slot).c_str() : "not generated");
            ImGui::PopFont();
        }
        ImGui::EndTable();
    }
    ui::endCard();
}

void GroupPage::drawComparison(App& app) {
    University& u = app.university();
    const GroupPlanner planner(u);
    const Timetable& plan = u.groupTimetable();
    ui::beginCard("##groupcompare", 0.0f, 18.0f);
    ui::sectionTitle(ICON_SCALE_BALANCED "  Our plan vs the official schedule",
                     "The university's timetable must fit every student; ours only has to fit the three of us.");
    if (plan.empty()) {
        ui::textMuted("Generate our plan to compare it with the official schedule.");
        ui::endCard();
        return;
    }
    const PlanComparison cmp = planner.compare(plan);
    const float avail = ImGui::GetContentRegionAvail().x;
    const float tableW = avail * 0.52f;
    ImGui::BeginGroup();
    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp |
                                  ImGuiTableFlags_PadOuterX;
    if (ImGui::BeginTable("##cmp", 3, flags, ImVec2(tableW, 0))) {
        ImGui::TableSetupColumn("Measure", ImGuiTableColumnFlags_WidthStretch, 2.6f);
        ImGui::TableSetupColumn("Official", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("Ours", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ui::tableHeaderRow();
        struct Row {
            const char* label;
            int official;
            int ours;
            bool lowerIsBetter;
            const char* unit;
        };
        const Row rows[] = {
            {"Exams with a date", cmp.official.exams, cmp.ours.exams, false, ""},
            {"Different sittings (time slots)", cmp.official.slots, cmp.ours.slots, true, ""},
            {"Exam days", cmp.official.days, cmp.ours.days, true, ""},
            {"Calendar span, first to last exam", cmp.official.spanDays, cmp.ours.spanDays, true, " days"},
            {"Two exams on one day (member-pairs)", cmp.official.sameDayPairs, cmp.ours.sameDayPairs, true, ""},
            {"Most exams one of us has in a day", cmp.official.maxPerDay, cmp.ours.maxPerDay, true, ""},
            {"Clashes (same time)", cmp.official.clashes, cmp.ours.clashes, true, ""},
        };
        for (const Row& r : rows) {
            ImGui::TableNextRow(ImGuiTableRowFlags_None, ui::rowHeight());
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(r.label);
            for (int c = 0; c < 2; ++c) {
                ImGui::TableSetColumnIndex(c + 1);
                ImGui::AlignTextToFramePadding();
                const int value = c == 0 ? r.official : r.ours;
                const int other = c == 0 ? r.ours : r.official;
                const bool better = r.lowerIsBetter && value < other;
                const std::string text = std::to_string(value) + r.unit;
                if (better) {
                    ui::textColored(col::successText, (text + "  " ICON_CHECK).c_str());
                } else {
                    ImGui::TextUnformatted(text.c_str());
                }
            }
        }
        ImGui::EndTable();
    }
    ImGui::EndGroup();
    ImGui::SameLine(0, px(24));
    ImGui::BeginGroup();
    ui::label("What this tells us");
    ImGui::PushTextWrapPos(0.0f);
    auto bullet = [](const std::string& s) {
        ImGui::Bullet();
        ImGui::TextUnformatted(s.c_str());
    };
    if (cmp.official.clashes == 0 && cmp.ours.clashes == 0) {
        bullet("Both schedules are clash-free for the three of us.");
    } else if (cmp.official.clashes > 0) {
        bullet(ui::format("The official schedule has %d clash(es) for us - ours has none.", cmp.official.clashes));
    }
    if (cmp.ours.slots > 0 && cmp.official.slots > 0) {
        if (cmp.ours.slots < cmp.official.slots) {
            bullet(ui::format("We need only %d time slots; the university uses %d different sittings for the same exams.",
                              cmp.ours.slots, cmp.official.slots));
        } else {
            bullet(ui::format("Both use %d sittings, but ours fit into %d day(s) instead of %d.", cmp.ours.slots,
                              cmp.ours.days, cmp.official.days));
        }
        bullet(ui::format("Our exams span %d day(s) instead of %d.", cmp.ours.spanDays, cmp.official.spanDays));
    }
    if (cmp.ours.sameDayPairs > cmp.official.sameDayPairs) {
        bullet(ui::format("The price of being compact: more days with two exams (%d vs %d). Fewer slots is not automatically kinder.",
                          cmp.ours.sameDayPairs, cmp.official.sameDayPairs));
    } else {
        bullet("Our plan does not add any extra same-day exams compared with the official one.");
    }
    if (cmp.missingOfficial > 0) {
        bullet(ui::format("%d exam(s) have no official date yet - add them with \"Add a real exam\".", cmp.missingOfficial));
    }
    ImGui::PopTextWrapPos();
    ImGui::EndGroup();
    ui::endCard();
}

void GroupPage::drawPersonal(App& app) {
    University& u = app.university();
    const GroupPlanner planner(u);
    const Timetable& plan = u.groupTimetable();
    const std::vector<const Student*> members = planner.members();
    if (plan.empty() || members.empty()) {
        return;
    }
    ui::textBold(ICON_CALENDAR_DAYS "  Personal timetables from our plan");
    ImGui::Dummy(ImVec2(0, px(2)));
    const float w = ui::columnWidth(static_cast<int>(members.size()), px(14));
    for (std::size_t i = 0; i < members.size(); ++i) {
        if (i > 0) {
            ImGui::SameLine(0, px(14));
        }
        const Student* m = members[i];
        ui::beginCard(ui::format("##personal%d", static_cast<int>(i)).c_str(), w, 16.0f);
        ui::avatar(ui::initials(m->name()).c_str(), theme::memberColor(static_cast<int>(i)), 30);
        ImGui::SameLine(0, px(10));
        ImGui::AlignTextToFramePadding();
        ui::textBold(m->name().c_str());
        ui::separator(4, 6);
        std::vector<const Exam*> exams = u.examsOfStudent(m->id());
        std::stable_sort(exams.begin(), exams.end(), [&](const Exam* a, const Exam* b) {
            const int sa = plan.slotOf(a->id());
            const int sb = plan.slotOf(b->id());
            return (sa < 0 ? 1000 : sa) < (sb < 0 ? 1000 : sb);
        });
        for (const Exam* e : exams) {
            const int slot = plan.slotOf(e->id());
            ImGui::PushID(e->id().c_str());
            ui::slotChip(slot, nullptr, true);
            ImGui::SameLine(0, px(10));
            ImGui::BeginGroup();
            ui::textBold(e->courseCode().c_str());
            ImGui::PushFont(theme::fonts().caption);
            ui::textMuted(slot >= 0 ? app.groupSlotLabel(slot).c_str() : "not in our plan");
            ImGui::PopFont();
            ImGui::EndGroup();
            ImGui::PopID();
        }
        ui::endCard();
    }
}

void GroupPage::drawMembersDialog(App& app) {
    University& u = app.university();
    if (membersRequested_) {
        memberPick_ = u.groupMemberIds();
        memberSearch_.clear();
        ImGui::OpenPopup("##membersdialog");
        membersRequested_ = false;
    }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(26), px(22)));
    if (ImGui::BeginPopupModal("##membersdialog", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove)) {
        ui::heading(ICON_USER_GROUP "  Choose the group members");
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted("Pick 1 to 3 students. New people can be added on the Students page first.");
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(px(480), px(6)));
        ui::searchBox("##membersearch", memberSearch_, "Search students", px(480));
        ImGui::BeginChild("##memberlist", ImVec2(px(480), px(300)), ImGuiChildFlags_Borders);
        for (const Student* s : u.students().all()) {
            if (!memberSearch_.empty() && !text::containsIgnoreCase(s->name(), memberSearch_) &&
                !text::containsIgnoreCase(s->id(), memberSearch_)) {
                continue;
            }
            bool picked = memberPick_.count(s->id()) > 0;
            ImGui::BeginDisabled(!picked && memberPick_.size() >= University::kGroupSize);
            if (ImGui::Checkbox((s->id() + "   " + s->name()).c_str(), &picked)) {
                if (picked) {
                    memberPick_.insert(s->id());
                } else {
                    memberPick_.erase(s->id());
                }
            }
            ImGui::EndDisabled();
        }
        ImGui::EndChild();
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted(ui::format("%d of 3 selected. Changing members clears our plan.", static_cast<int>(memberPick_.size())).c_str());
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(0, px(8)));
        const char* saveLabel = ICON_CHECK "  Save members";
        ui::rightAlign(ui::buttonWidth("Cancel") + ui::buttonWidth(saveLabel) + px(10));
        if (ui::button("Cancel")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        ImGui::BeginDisabled(memberPick_.empty());
        if (ui::primaryButton(saveLabel)) {
            if (app.commit(u.setGroupMembers(std::vector<std::string>(memberPick_.begin(), memberPick_.end())))) {
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::EndDisabled();
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
}

void GroupPage::drawExamDialog(App& app) {
    University& u = app.university();
    if (examRequested_) {
        ImGui::OpenPopup("##groupexamdialog");
        examRequested_ = false;
    }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(26), px(22)));
    if (ImGui::BeginPopupModal("##groupexamdialog", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove)) {
        const GroupPlanner planner(u);
        const std::vector<const Student*> members = planner.members();
        std::vector<std::string> memberNames;
        for (const Student* m : members) {
            memberNames.push_back(m->name() + "  (" + m->id() + ")");
        }
        ui::heading(ICON_PLUS "  Add a real course and its official exam");
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted("The course is created if it does not exist, the member is registered, and the exam gets its official date.");
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(px(500), px(6)));
        formMember_ = std::clamp(formMember_, 0, std::max(0, static_cast<int>(members.size()) - 1));
        ui::fieldCombo("Group member", "##member", formMember_, memberNames, px(500));
        ImGui::Dummy(ImVec2(0, px(4)));
        ui::fieldText("Course code (as on the transcript)", "##code", formCode_, "e.g. CSC310", px(500));
        const std::string code = text::normalizeId(formCode_);
        const bool exists = !code.empty() && u.courses().contains(code);
        if (exists) {
            ImGui::PushFont(theme::fonts().caption);
            ui::textColored(col::successText, (ICON_CIRCLE_CHECK "  Existing course: " + u.courseTitle(code)).c_str());
            ImGui::PopFont();
        } else if (!code.empty()) {
            ImGui::Dummy(ImVec2(0, px(4)));
            ui::fieldText("Course title (new course)", "##title", formTitle_, "e.g. Operating Systems", px(500));
            ImGui::Dummy(ImVec2(0, px(4)));
            const float half = (px(500) - px(12)) * 0.5f;
            const float rowY = ImGui::GetCursorPosY();
            ImGui::BeginGroup();
            ui::fieldText("Department", "##dept", formDepartment_, "e.g. Computer Engineering", half);
            ImGui::EndGroup();
            ui::sameLineTop(rowY, px(12));
            ImGui::BeginGroup();
            ui::fieldInt("Credits", "##credits", formCredits_, 0, Course::kMaxCredits, half);
            ImGui::EndGroup();
        }
        ImGui::Dummy(ImVec2(0, px(4)));
        const float third = (px(500) - px(24)) / 3.0f;
        const float rowY = ImGui::GetCursorPosY();
        ImGui::BeginGroup();
        ui::fieldText("Official date", "##date", formDate_, "2026-12-15", third);
        ImGui::EndGroup();
        ui::sameLineTop(rowY, px(12));
        ImGui::BeginGroup();
        ui::fieldText("Starts", "##start", formStart_, "09:00", third);
        ImGui::EndGroup();
        ui::sameLineTop(rowY, px(12));
        ImGui::BeginGroup();
        ui::fieldText("Ends", "##end", formEnd_, "11:00", third);
        ImGui::EndGroup();
        ImGui::Dummy(ImVec2(0, px(4)));
        ui::fieldInt("Exam duration if the exam is new (minutes)", "##duration", formDuration_, Exam::kMinDuration, Exam::kMaxDuration, px(500));
        ui::fieldError(formError_);
        ImGui::Dummy(ImVec2(0, px(10)));
        const char* saveLabel = ICON_CHECK "  Save";
        ui::rightAlign(ui::buttonWidth("Cancel") + ui::buttonWidth(saveLabel) + px(10));
        if (ui::button("Cancel")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ui::primaryButton(saveLabel) && !members.empty()) {
            try {
                const std::string sid = members[static_cast<std::size_t>(formMember_)]->id();
                if (!text::isValidId(code, 3, 12)) {
                    throw std::invalid_argument("Course code: use 3-12 letters/digits, e.g. CSC310.");
                }
                OfficialSlot official;
                const bool hasDate = !text::trim(formDate_).empty();
                if (hasDate) {
                    if (!Date::tryParse(text::trim(formDate_), official.date)) {
                        throw std::invalid_argument("Official date must look like 2026-12-15 (YYYY-MM-DD).");
                    }
                    if (!timeutil::tryParseClock(text::trim(formStart_), official.startMinutes) ||
                        !timeutil::tryParseClock(text::trim(formEnd_), official.endMinutes)) {
                        throw std::invalid_argument("Times must look like 09:00 (24-hour clock).");
                    }
                }
                if (!exists) {
                    const OpResult r = u.addCourse(Course(code, text::trim(formTitle_), formCredits_, text::trim(formDepartment_)));
                    if (!r.ok) {
                        throw std::invalid_argument(r.message);
                    }
                }
                if (!u.registrations().contains(sid, code)) {
                    const OpResult r = u.registerStudent(sid, code);
                    if (!r.ok) {
                        throw std::invalid_argument(r.message);
                    }
                }
                std::vector<const Exam*> exams = u.examsOfCourse(code);
                std::string examId;
                if (exams.empty()) {
                    examId = u.suggestExamId(code, ExamType::Final);
                    const OpResult r = u.addExam(Exam(examId, code, ExamType::Final, formDuration_));
                    if (!r.ok) {
                        throw std::invalid_argument(r.message);
                    }
                } else {
                    examId = exams.front()->id();
                }
                if (hasDate) {
                    Exam updated = *u.exams().find(examId);
                    updated.setOfficialSlot(official);
                    const OpResult r = u.updateExam(updated);
                    if (!r.ok) {
                        throw std::invalid_argument(r.message);
                    }
                }
                u.groupTimetable().clearAssignments(); // our plan must be regenerated with the new data
                app.changed(code + " saved for " + app.studentName(sid) + ". Regenerate our plan to include it.");
                ImGui::CloseCurrentPopup();
            } catch (const std::exception& error) {
                formError_ = error.what();
                app.changed(); // anything that was already created is saved
            }
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
}
