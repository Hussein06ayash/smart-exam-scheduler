// RegistrationsPage - who takes which course (the edges of the conflict graph come from here).
#include "Icons.h"
#include "Pages.h"
#include "TextUtils.h"
#include "Theme.h"
#include "Widgets.h"

#include <algorithm>

using theme::px;
namespace col = theme::color;

const char* RegistrationsPage::subtitle() const {
    return "Who takes which course - every shared student becomes a conflict between two exams";
}
const char* RegistrationsPage::icon() const { return ICON_CLIPBOARD_LIST; }

void RegistrationsPage::draw(App& app) {
    University& u = app.university();

    // ---- statistics ----
    std::string popular = "-";
    std::size_t popularCount = 0;
    for (const Course* c : u.courses().all()) {
        const std::size_t n = u.registrations().countForCourse(c->code());
        if (n > popularCount) {
            popularCount = n;
            popular = c->code();
        }
    }
    std::string busiest = "-";
    std::size_t busiestCount = 0;
    for (const Student* s : u.students().all()) {
        const std::size_t n = u.registrations().countForStudent(s->id());
        if (n > busiestCount) {
            busiestCount = n;
            busiest = s->name();
        }
    }
    const float kw = ui::columnWidth(3, px(14));
    ui::kpiCard("##regtotal", ICON_CLIPBOARD_LIST, IM_COL32(13, 148, 136, 255), "Registrations",
                std::to_string(u.registrations().size()).c_str(),
                ui::format("%.1f courses per student on average",
                           u.students().empty() ? 0.0
                                                : static_cast<double>(u.registrations().size()) /
                                                      static_cast<double>(u.students().size()))
                    .c_str(),
                kw);
    ImGui::SameLine(0, px(14));
    ui::kpiCard("##regpopular", ICON_BOOK, IM_COL32(124, 58, 237, 255), "Largest class", popular.c_str(),
                ui::format("%d students - the biggest exam", static_cast<int>(popularCount)).c_str(), kw);
    ImGui::SameLine(0, px(14));
    ui::kpiCard("##regbusiest", ICON_USER_GRADUATE, col::accent, "Busiest student", std::to_string(busiestCount).c_str(),
                (busiest + " - needs at least this many slots").c_str(), kw);
    ImGui::Dummy(ImVec2(0, px(6)));

    // ---- new registration ----
    ui::beginCard("##newreg", 0.0f, 18.0f);
    ui::sectionTitle(ICON_PLUS "  New registration");
    std::vector<std::string> studentLabels, studentIds, courseLabels, courseCodes;
    for (const Student* s : u.students().all()) {
        studentLabels.push_back(s->id() + "  " + s->name());
        studentIds.push_back(s->id());
    }
    for (const Course* c : u.courses().all()) {
        courseLabels.push_back(c->code() + "  " + c->title());
        courseCodes.push_back(c->code());
    }
    if (studentPick_ >= static_cast<int>(studentIds.size())) {
        studentPick_ = -1;
    }
    if (coursePick_ >= static_cast<int>(courseCodes.size())) {
        coursePick_ = -1;
    }
    static std::string studentFilter, courseFilter;
    const float buttonW = ui::buttonWidth(ICON_CHECK "  Register");
    const float comboW = (ImGui::GetContentRegionAvail().x - buttonW - px(24)) * 0.5f;
    common::searchableCombo("##regstudent", studentPick_, studentLabels, studentFilter, comboW, "Choose a student...");
    ImGui::SameLine(0, px(12));
    common::searchableCombo("##regcourse", coursePick_, courseLabels, courseFilter, comboW, "Choose a course...");
    ImGui::SameLine(0, px(12));
    ImGui::BeginDisabled(studentPick_ < 0 || coursePick_ < 0);
    if (ui::primaryButton(ICON_CHECK "  Register") && studentPick_ >= 0 && coursePick_ >= 0) {
        app.commit(u.registerStudent(studentIds[static_cast<std::size_t>(studentPick_)],
                                     courseCodes[static_cast<std::size_t>(coursePick_)]));
    }
    ImGui::EndDisabled();
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(6)));

    // ---- all registrations ----
    ui::searchBox("##search", search_, "Filter by student, name or course", px(340));
    ImGui::Dummy(ImVec2(0, px(2)));
    const float height = std::max(px(380), ImGui::GetContentRegionAvail().y - px(34));
    ui::beginCard("##regtable", 0.0f, 6.0f);
    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_PadOuterX;
    if (ImGui::BeginTable("##registrations", 6, flags, ImVec2(0, height - px(14)))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Student", ImGuiTableColumnFlags_WidthFixed, px(86));
        ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 1.8f);
        ImGui::TableSetupColumn("Course", ImGuiTableColumnFlags_WidthFixed, px(90));
        ImGui::TableSetupColumn("Title", ImGuiTableColumnFlags_WidthStretch, 2.2f);
        ImGui::TableSetupColumn("Exam slot", ImGuiTableColumnFlags_WidthStretch, 1.8f);
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, px(44));
        ui::tableHeaderRow();
        int shown = 0;
        for (const Registration& r : u.registrations().all()) {
            const std::string name = app.studentName(r.studentId());
            const std::string title = u.courseTitle(r.courseCode());
            if (!search_.empty() && !text::containsIgnoreCase(r.studentId(), search_) &&
                !text::containsIgnoreCase(name, search_) && !text::containsIgnoreCase(r.courseCode(), search_) &&
                !text::containsIgnoreCase(title, search_)) {
                continue;
            }
            ++shown;
            ImGui::PushID((r.studentId() + "|" + r.courseCode()).c_str());
            ImGui::TableNextRow(ImGuiTableRowFlags_None, ui::rowHeight());
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ImGui::PushFont(theme::fonts().bodyBold);
            ImGui::TextUnformatted(r.studentId().c_str());
            ImGui::PopFont();
            ImGui::TableSetColumnIndex(1);
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(name.c_str());
            ImGui::TableSetColumnIndex(2);
            ImGui::AlignTextToFramePadding();
            ImGui::PushFont(theme::fonts().bodyBold);
            ImGui::TextUnformatted(r.courseCode().c_str());
            ImGui::PopFont();
            ImGui::TableSetColumnIndex(3);
            ImGui::AlignTextToFramePadding();
            ui::textMuted(title.c_str());
            ImGui::TableSetColumnIndex(4);
            const std::vector<const Exam*> exams = u.examsOfCourse(r.courseCode());
            if (!exams.empty()) {
                const int slot = u.timetable().slotOf(exams.front()->id());
                ui::centerY(ImGui::GetTextLineHeight());
                ui::slotChip(slot, nullptr, true);
                if (slot >= 0) {
                    ImGui::SameLine(0, px(8));
                    ImGui::PushFont(theme::fonts().caption);
                    ui::textMuted(app.slotLabel(slot).c_str());
                    ImGui::PopFont();
                }
            }
            ImGui::TableSetColumnIndex(5);
            if (ui::iconButton("drop", ICON_TRASH_CAN, "Drop this registration")) {
                const std::string sid = r.studentId();
                const std::string code = r.courseCode();
                ImGui::PopID();
                app.commit(u.dropRegistration(sid, code));
                break; // the set changed - stop iterating this frame
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
        if (shown == 0) {
            ui::emptyState(ICON_MAGNIFYING_GLASS, "No registrations match", "Try a different filter.");
        }
    }
    ui::endCard();
}
