// PageCommon - pieces of UI used by several pages (calendar grid, tooltips, combos).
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

namespace common {

std::vector<std::string> strategyNames() {
    std::vector<std::string> names;
    for (StrategyId id : StrategyFactory::allIds()) {
        names.push_back(Scheduler::strategyName(id));
    }
    return names;
}

StrategyId strategyAt(int index) {
    const std::vector<StrategyId> ids = StrategyFactory::allIds();
    if (index < 0 || index >= static_cast<int>(ids.size())) {
        return StrategyId::DSatur;
    }
    return ids[static_cast<std::size_t>(index)];
}

std::string memberShortNames(App& app, const std::vector<std::string>& studentIds, bool initialsOnly) {
    const University& u = app.university();
    const std::set<std::string> members = u.groupMemberIds();
    std::vector<std::string> names;
    for (const std::string& id : studentIds) {
        if (members.count(id) == 0) {
            continue;
        }
        const std::string first = ui::firstName(app.studentName(id));
        names.push_back(initialsOnly ? first.substr(0, 1) : first);
    }
    if (names.size() == members.size() && members.size() == University::kGroupSize) {
        return "all 3";
    }
    return text::join(names, initialsOnly ? "+" : ", ");
}

void examTooltip(App& app, const std::string& examId, bool groupPlan) {
    const University& u = app.university();
    const Exam* exam = u.exams().find(examId);
    if (exam == nullptr) {
        return;
    }
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(px(340));
    ImGui::PushFont(theme::fonts().bodyBold);
    ImGui::TextUnformatted((exam->courseCode() + "  " + u.courseTitle(exam->courseCode())).c_str());
    ImGui::PopFont();
    ImGui::PushFont(theme::fonts().caption);
    ui::textMuted(ui::format("%s  ·  %s  ·  %d min", exam->id().c_str(), toString(exam->type()).c_str(),
                             exam->durationMinutes())
                      .c_str());
    const std::vector<std::string> students = u.studentsOfExam(examId);
    const Timetable& tt = groupPlan ? u.groupTimetable() : u.timetable();
    const int slot = tt.slotOf(examId);
    ImGui::Dummy(ImVec2(0, px(2)));
    if (slot >= 0) {
        ui::slotChip(slot, nullptr, true);
        ImGui::SameLine(0, px(6));
        ImGui::TextUnformatted((groupPlan ? app.groupSlotLabel(slot) : app.slotLabel(slot)).c_str());
    } else {
        ui::textMuted("Not scheduled yet");
    }
    if (groupPlan) {
        const std::string who = memberShortNames(app, students, false);
        if (!who.empty()) {
            ImGui::TextUnformatted(("Sat by: " + who).c_str());
        }
    } else {
        ImGui::TextUnformatted(ui::format("%d student%s", static_cast<int>(students.size()),
                                          students.size() == 1 ? "" : "s")
                                   .c_str());
    }
    if (exam->hasOfficialSlot()) {
        ui::textMuted(("Official date: " + exam->officialSlot().label()).c_str());
    }
    ImGui::PopFont();
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

namespace {

void examPill(App& app, const std::string& examId, int slot, bool forGroup, bool compact, float width) {
    const University& u = app.university();
    const Exam* exam = u.exams().find(examId);
    const std::string code = exam != nullptr ? exam->courseCode() : examId;
    const std::vector<std::string> students = u.studentsOfExam(examId);
    std::string detail;
    if (forGroup) {
        detail = memberShortNames(app, students, false);
    } else {
        detail = std::to_string(students.size());
    }
    const float h = compact ? px(26) : px(30);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::PushID(examId.c_str());
    ImGui::InvisibleButton("##pill", ImVec2(width, h));
    const bool hovered = ImGui::IsItemHovered();
    ImGui::PopID();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImU32 bg = hovered ? theme::mix(theme::slotColor(slot), col::surface, 0.72f) : theme::slotSoftColor(slot);
    dl->AddRectFilled(p, ImVec2(p.x + width, p.y + h), bg, px(6));
    dl->AddRectFilled(p, ImVec2(p.x + px(4), p.y + h), theme::slotColor(slot), px(6), ImDrawFlags_RoundCornersLeft);
    ImGui::PushFont(compact ? theme::fonts().captionBold : theme::fonts().bodyBold);
    const ImVec2 cs = ImGui::CalcTextSize(code.c_str());
    dl->AddText(ImVec2(p.x + px(11), p.y + (h - cs.y) * 0.5f), col::text, code.c_str());
    ImGui::PopFont();
    ImGui::PushFont(theme::fonts().caption);
    const std::string right = forGroup ? detail : (detail + " " + ICON_USERS);
    const ImVec2 ds = ImGui::CalcTextSize(right.c_str());
    if (p.x + px(11) + cs.x + px(10) + ds.x < p.x + width - px(8)) {
        dl->AddText(ImVec2(p.x + width - ds.x - px(9), p.y + (h - ds.y) * 0.5f), col::textMuted, right.c_str());
    }
    ImGui::PopFont();
    if (hovered) {
        examTooltip(app, examId, forGroup);
    }
}

} // namespace

void calendar(App& app, const Timetable& timetable, bool forGroup, bool compact) {
    if (timetable.empty()) {
        ui::emptyState(ICON_CALENDAR_DAYS, forGroup ? "Our plan has not been generated yet" : "No timetable yet",
                       forGroup ? "Press \"Generate our plan\" to color our group's graph."
                                : "Press \"Generate timetable\" to color the conflict graph - each color becomes a time slot.");
        return;
    }
    const TimetableConfig& config = timetable.config();
    const int perDay = std::max(1, config.periodsPerDay());
    const int highest = timetable.highestSlot();
    const int days = highest / perDay + 1;
    const std::map<int, std::vector<std::string>> bySlot = timetable.examsBySlot();

    const ImGuiTableFlags flags = ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_BordersInnerH |
                                  ImGuiTableFlags_BordersOuter | ImGuiTableFlags_SizingStretchSame;
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(px(10), px(compact ? 7.0f : 9.0f)));
    ImGui::PushStyleColor(ImGuiCol_TableBorderStrong, col::border);
    ImGui::PushStyleColor(ImGuiCol_TableBorderLight, col::border);
    if (ImGui::BeginTable(forGroup ? "##calendar_group" : "##calendar", perDay + 1, flags)) {
        ImGui::TableSetupColumn("Day", ImGuiTableColumnFlags_WidthFixed, px(compact ? 118.0f : 132.0f));
        for (int p = 0; p < perDay; ++p) {
            ImGui::TableSetupColumn(config.periods()[static_cast<std::size_t>(p)].label().c_str());
        }
        // header row
        ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
        for (int c = 0; c <= perDay; ++c) {
            ImGui::TableSetColumnIndex(c);
            ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, col::surfaceAlt);
            ImGui::PushFont(theme::fonts().captionBold);
            if (c == 0) {
                ui::textMuted("EXAM DAY");
            } else {
                const Period& period = config.periods()[static_cast<std::size_t>(c - 1)];
                ui::textMuted((std::string(ICON_CLOCK "  ") + period.label()).c_str());
            }
            ImGui::PopFont();
        }
        for (int d = 0; d < days; ++d) {
            ImGui::TableNextRow(ImGuiTableRowFlags_None, px(compact ? 44.0f : 52.0f));
            ImGui::TableSetColumnIndex(0);
            const Date date = config.examDay(d);
            ImGui::PushFont(theme::fonts().bodyBold);
            ImGui::TextUnformatted(date.pretty().c_str());
            ImGui::PopFont();
            ImGui::PushFont(theme::fonts().caption);
            ui::textMuted(ui::format("Day %d", d + 1).c_str());
            ImGui::PopFont();
            for (int p = 0; p < perDay; ++p) {
                ImGui::TableSetColumnIndex(p + 1);
                const int slot = d * perDay + p;
                const auto it = bySlot.find(slot);
                ImGui::PushID(slot);
                ui::slotChip(slot, nullptr, true);
                if (it != bySlot.end()) {
                    ImGui::SameLine(0, px(6));
                    ImGui::PushFont(theme::fonts().caption);
                    ui::textMuted(ui::format("%d exam%s", static_cast<int>(it->second.size()),
                                             it->second.size() == 1 ? "" : "s")
                                      .c_str());
                    ImGui::PopFont();
                    const float w = ImGui::GetContentRegionAvail().x;
                    for (const std::string& examId : it->second) {
                        examPill(app, examId, slot, forGroup, compact, w);
                    }
                } else {
                    ImGui::SameLine(0, px(6));
                    ImGui::PushFont(theme::fonts().caption);
                    ui::textColored(col::textFaint, "free");
                    ImGui::PopFont();
                }
                ImGui::PopID();
            }
        }
        ImGui::EndTable();
    }
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar();
}

bool searchableCombo(const char* id, int& current, const std::vector<std::string>& items, std::string& filter,
                     float width, const char* placeholder) {
    bool changed = false;
    const char* preview =
        current >= 0 && current < static_cast<int>(items.size()) ? items[static_cast<std::size_t>(current)].c_str() : placeholder;
    if (ui::beginCombo(id, preview, width, ImGuiComboFlags_HeightLarge)) {
        if (ImGui::IsWindowAppearing()) {
            filter.clear();
            ImGui::SetKeyboardFocusHere();
        }
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputTextWithHint("##filter", ICON_MAGNIFYING_GLASS "  Type to filter", &filter);
        for (std::size_t i = 0; i < items.size(); ++i) {
            if (!filter.empty() && !text::containsIgnoreCase(items[i], filter)) {
                continue;
            }
            const bool selected = static_cast<int>(i) == current;
            if (ImGui::Selectable(items[i].c_str(), selected)) {
                current = static_cast<int>(i);
                changed = true;
            }
        }
        ImGui::EndCombo();
    }
    return changed;
}

} // namespace common
