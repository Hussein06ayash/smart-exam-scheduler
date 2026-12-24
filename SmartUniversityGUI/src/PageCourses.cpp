// CoursesPage - the course catalogue with class lists and exams.
#include "Icons.h"
#include "Pages.h"
#include "TextUtils.h"
#include "Theme.h"
#include "Widgets.h"

#include <algorithm>

using theme::px;
namespace col = theme::color;

const char* CoursesPage::subtitle() const { return "The course catalogue - class lists, exams, add, edit and delete"; }
const char* CoursesPage::icon() const { return ICON_BOOK; }

void CoursesPage::prepareTourView(App& app, int) {
    selected_ = app.university().courses().contains("COE418") ? "COE418" : "";
}

void CoursesPage::draw(App& app) {
    University& u = app.university();
    ui::searchBox("##search", search_, "Search by code, title or department", px(340));
    ImGui::SameLine();
    const char* addLabel = ICON_PLUS "  Add course";
    ui::rightAlign(ui::buttonWidth(addLabel));
    if (ui::primaryButton(addLabel)) {
        editing_ = false;
        formCode_.clear();
        formTitle_.clear();
        formDepartment_.clear();
        formCredits_ = 3;
        formError_.clear();
        dialogRequested_ = true;
    }
    ImGui::Dummy(ImVec2(0, px(4)));

    const float avail = ImGui::GetContentRegionAvail().x;
    const float detailW = std::max(px(380), avail * 0.36f);
    const float tableW = avail - detailW - px(16);
    const float height = std::max(px(460), ImGui::GetContentRegionAvail().y - px(34));

    // ---- table ----
    ImGui::BeginGroup();
    ui::beginCard("##coursestable", tableW, 6.0f);
    std::vector<const Course*> rows = u.courses().where([&](const Course& c) {
        return search_.empty() || text::containsIgnoreCase(c.code(), search_) || text::containsIgnoreCase(c.title(), search_) ||
               text::containsIgnoreCase(c.department(), search_);
    });
    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_Sortable | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_PadOuterX;
    if (ImGui::BeginTable("##courses", 6, flags, ImVec2(0, height - px(14)))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Code", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_WidthFixed, px(84), 0);
        ImGui::TableSetupColumn("Title", ImGuiTableColumnFlags_WidthStretch, 2.6f, 1);
        ImGui::TableSetupColumn("Department", ImGuiTableColumnFlags_WidthStretch, 1.6f, 2);
        ImGui::TableSetupColumn("Credits", ImGuiTableColumnFlags_WidthFixed, px(60), 3);
        ImGui::TableSetupColumn("Students", ImGuiTableColumnFlags_WidthFixed, px(72), 4);
        ImGui::TableSetupColumn("Exams", ImGuiTableColumnFlags_WidthFixed, px(58), 5);
        ui::tableHeaderRow();
        if (ImGuiTableSortSpecs* specs = ImGui::TableGetSortSpecs()) {
            if (specs->SpecsCount > 0) {
                const ImGuiTableColumnSortSpecs& s = specs->Specs[0];
                const bool asc = s.SortDirection != ImGuiSortDirection_Descending;
                std::stable_sort(rows.begin(), rows.end(), [&](const Course* a, const Course* b) {
                    int cmp = 0;
                    switch (s.ColumnUserID) {
                    case 1: cmp = a->title().compare(b->title()); break;
                    case 2: cmp = a->department().compare(b->department()); break;
                    case 3: cmp = a->credits() - b->credits(); break;
                    case 4:
                        cmp = static_cast<int>(u.registrations().countForCourse(a->code())) -
                              static_cast<int>(u.registrations().countForCourse(b->code()));
                        break;
                    case 5:
                        cmp = static_cast<int>(u.examsOfCourse(a->code()).size()) -
                              static_cast<int>(u.examsOfCourse(b->code()).size());
                        break;
                    default: cmp = a->code().compare(b->code()); break;
                    }
                    return asc ? cmp < 0 : cmp > 0;
                });
            }
        }
        for (const Course* c : rows) {
            ImGui::PushID(c->code().c_str());
            ImGui::TableNextRow(ImGuiTableRowFlags_None, ui::rowHeight());
            ImGui::TableSetColumnIndex(0);
            ImGui::PushFont(theme::fonts().bodyBold);
            if (ImGui::Selectable(c->code().c_str(), selected_ == c->code(),
                                  ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap,
                                  ImVec2(0, ImGui::GetFrameHeight()))) {
                selected_ = c->code();
            }
            ImGui::PopFont();
            ImGui::TableSetColumnIndex(1);
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(c->title().c_str());
            ImGui::TableSetColumnIndex(2);
            ImGui::AlignTextToFramePadding();
            ui::textMuted(c->department().c_str());
            ImGui::TableSetColumnIndex(3);
            ImGui::AlignTextToFramePadding();
            ImGui::Text("%d", c->credits());
            ImGui::TableSetColumnIndex(4);
            ImGui::AlignTextToFramePadding();
            ImGui::Text("%d", static_cast<int>(u.registrations().countForCourse(c->code())));
            ImGui::TableSetColumnIndex(5);
            ImGui::AlignTextToFramePadding();
            ImGui::Text("%d", static_cast<int>(u.examsOfCourse(c->code()).size()));
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    ui::endCard();
    ImGui::EndGroup();

    // ---- details ----
    ImGui::SameLine(0, px(16));
    ImGui::BeginGroup();
    const Course* course = selected_.empty() ? nullptr : u.courses().find(selected_);
    ui::beginCard("##coursedetail", ImGui::GetContentRegionAvail().x, 20.0f);
    if (course == nullptr) {
        ui::emptyState(ICON_BOOK_OPEN, "No course selected", "Pick a course to see its class list and exams.");
    } else {
        const std::string code = course->code();
        ImGui::PushFont(theme::fonts().title);
        ImGui::TextUnformatted(code.c_str());
        ImGui::PopFont();
        ImGui::PushFont(theme::fonts().bodyBold);
        ImGui::TextUnformatted(course->title().c_str());
        ImGui::PopFont();
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted(ui::format("%s  ·  %d credits", course->department().c_str(), course->credits()).c_str());
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(0, px(4)));
        if (ui::button(ICON_PEN "  Edit")) {
            editing_ = true;
            formCode_ = code;
            formTitle_ = course->title();
            formDepartment_ = course->department();
            formCredits_ = course->credits();
            formError_.clear();
            dialogRequested_ = true;
        }
        ImGui::SameLine();
        if (ui::button(ICON_TRASH_CAN "  Delete", ui::ButtonKind::GhostDanger)) {
            const std::size_t regs = u.registrations().countForCourse(code);
            const std::size_t exams = u.examsOfCourse(code).size();
            app.confirm("Delete " + code + "?",
                        "Deleting the course also deletes its " + std::to_string(exams) + " exam(s) and " +
                            std::to_string(regs) + " registration(s), and removes them from both timetables.",
                        "Delete course", true, [this, &app, code] {
                            if (app.commit(app.university().removeCourse(code))) {
                                selected_.clear();
                            }
                        });
        }
        ui::separator(8, 8);
        // exams
        const std::vector<const Exam*> exams = u.examsOfCourse(code);
        ui::sectionTitle(ui::format(ICON_FILE_LINES "  Exams (%d)", static_cast<int>(exams.size())).c_str());
        for (const Exam* e : exams) {
            const int slot = u.timetable().slotOf(e->id());
            ImGui::PushID(e->id().c_str());
            ui::slotChip(slot, nullptr, true);
            ImGui::SameLine(0, px(10));
            ImGui::BeginGroup();
            ImGui::PushFont(theme::fonts().bodyBold);
            ImGui::TextUnformatted((e->id() + "  ·  " + toString(e->type())).c_str());
            ImGui::PopFont();
            ImGui::PushFont(theme::fonts().caption);
            ui::textMuted((slot >= 0 ? app.slotLabel(slot) : std::string("Not scheduled")).c_str());
            if (e->hasOfficialSlot()) {
                ui::textMuted(("Official: " + e->officialSlot().label()).c_str());
            }
            ImGui::PopFont();
            ImGui::EndGroup();
            ImGui::PopID();
        }
        if (exams.empty()) {
            ui::textMuted("No exam yet - add one on the Exams page.");
        }
        ui::separator(8, 8);
        // class list
        const std::vector<std::string> students = u.registrations().studentsIn(code);
        ui::sectionTitle(ui::format(ICON_USERS "  Class list (%d)", static_cast<int>(students.size())).c_str());
        for (const std::string& sid : students) {
            const Student* s = u.students().find(sid);
            if (s == nullptr) {
                continue;
            }
            ui::avatar(ui::initials(s->name()).c_str(), s->isGroupMember() ? col::accent : IM_COL32(100, 116, 139, 255),
                       26);
            ImGui::SameLine(0, px(10));
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(s->name().c_str());
            ImGui::SameLine();
            ImGui::PushFont(theme::fonts().caption);
            ui::textMuted(sid.c_str());
            ImGui::PopFont();
        }
        if (students.empty()) {
            ui::textMuted("Nobody is registered yet.");
        }
    }
    ui::endCard();
    ImGui::EndGroup();
    drawDialog(app);
}

void CoursesPage::drawDialog(App& app) {
    if (dialogRequested_) {
        ImGui::OpenPopup("##coursedialog");
        dialogRequested_ = false;
    }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(26), px(22)));
    if (ImGui::BeginPopupModal("##coursedialog", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove)) {
        University& u = app.university();
        ui::heading(editing_ ? ICON_PEN "  Edit course" : ICON_PLUS "  Add a course");
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted("Codes are stored without spaces in capitals: \"cs 201\" becomes CS201.");
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(px(460), px(6)));
        const float half = (px(460) - px(12)) * 0.5f;
        const float rowY = ImGui::GetCursorPosY();
        ImGui::BeginGroup();
        ImGui::BeginDisabled(editing_);
        ui::fieldText("Course code", "##code", formCode_, "CS201", half);
        ImGui::EndDisabled();
        ImGui::EndGroup();
        ui::sameLineTop(rowY, px(12));
        ImGui::BeginGroup();
        ui::fieldInt("Credits (0-6)", "##credits", formCredits_, 0, Course::kMaxCredits, half);
        ImGui::EndGroup();
        ImGui::Dummy(ImVec2(0, px(4)));
        ui::fieldText("Title", "##title", formTitle_, "e.g. Data Structures", px(460));
        ImGui::Dummy(ImVec2(0, px(4)));
        ui::fieldText("Department", "##dept", formDepartment_, "e.g. Computer Science", px(460));
        ui::fieldError(formError_);
        ImGui::Dummy(ImVec2(0, px(10)));
        const char* saveLabel = editing_ ? ICON_CHECK "  Save changes" : ICON_PLUS "  Add course";
        ui::rightAlign(ui::buttonWidth("Cancel") + ui::buttonWidth(saveLabel) + px(10));
        if (ui::button("Cancel")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ui::primaryButton(saveLabel)) {
            try {
                const Course course(formCode_, text::trim(formTitle_), formCredits_, text::trim(formDepartment_));
                const OpResult r = editing_ ? u.updateCourse(course) : u.addCourse(course);
                if (!r.ok) {
                    formError_ = r.message;
                } else {
                    app.commit(r);
                    selected_ = course.code();
                    ImGui::CloseCurrentPopup();
                }
            } catch (const std::exception& error) {
                formError_ = error.what();
            }
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
}
