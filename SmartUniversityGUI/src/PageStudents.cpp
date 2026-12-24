// StudentsPage - list, search, add, edit and delete students; manage their registrations.
#include "Icons.h"
#include "Pages.h"
#include "TextUtils.h"
#include "Theme.h"
#include "Widgets.h"
#include "misc/cpp/imgui_stdlib.h"

#include <algorithm>

using theme::px;
namespace col = theme::color;

const char* StudentsPage::subtitle() const { return "Everyone who sits exams - search, add, edit, delete and register in courses"; }
const char* StudentsPage::icon() const { return ICON_USERS; }

void StudentsPage::prepareTourView(App& app, int view) {
    selected_ = app.university().students().contains("S2001") ? "S2001" : "";
    if (view == 1) {
        openDialog(app, "");
        formName_ = "Lina Haddad";
        formMajor_ = "Computer Engineering";
        formYear_ = 2;
    }
}

void StudentsPage::draw(App& app) {
    ui::searchBox("##search", search_, "Search by ID, name or major", px(320));
    ImGui::SameLine(0, px(12));
    ui::segmented("##filter", {"All students", "Our group"}, filter_);
    ImGui::SameLine();
    const char* addLabel = ICON_USER_PLUS "  Add student";
    ui::rightAlign(ui::buttonWidth(addLabel));
    if (ui::primaryButton(addLabel)) {
        openDialog(app, "");
    }
    ImGui::Dummy(ImVec2(0, px(4)));

    const float avail = ImGui::GetContentRegionAvail().x;
    const float detailW = std::max(px(380), avail * 0.36f);
    const float tableW = avail - detailW - px(16);
    const float height = std::max(px(460), ImGui::GetContentRegionAvail().y - px(34));
    ImGui::BeginGroup();
    ui::beginCard("##studentstable", tableW, 6.0f);
    drawTable(app, height - px(14));
    ui::endCard();
    ImGui::EndGroup();
    ImGui::SameLine(0, px(16));
    ImGui::BeginGroup();
    drawDetails(app);
    ImGui::EndGroup();
    drawDialog(app);
}

void StudentsPage::drawTable(App& app, float height) {
    University& u = app.university();
    std::vector<const Student*> rows = u.students().where([&](const Student& s) {
        if (filter_ == 1 && !s.isGroupMember()) {
            return false;
        }
        return search_.empty() || text::containsIgnoreCase(s.id(), search_) || text::containsIgnoreCase(s.name(), search_) ||
               text::containsIgnoreCase(s.major(), search_);
    });
    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_Sortable | ImGuiTableFlags_SizingStretchProp |
                                  ImGuiTableFlags_PadOuterX;
    if (!ImGui::BeginTable("##students", 6, flags, ImVec2(0, height))) {
        return;
    }
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_WidthFixed, px(78), 0);
    ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 2.2f, 1);
    ImGui::TableSetupColumn("Major", ImGuiTableColumnFlags_WidthStretch, 2.0f, 2);
    ImGui::TableSetupColumn("Year", ImGuiTableColumnFlags_WidthFixed, px(48), 3);
    ImGui::TableSetupColumn("Courses", ImGuiTableColumnFlags_WidthFixed, px(70), 4);
    ImGui::TableSetupColumn("Group", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort, px(74), 5);
    ui::tableHeaderRow();
    if (ImGuiTableSortSpecs* specs = ImGui::TableGetSortSpecs()) {
        if (specs->SpecsCount > 0) {
            const ImGuiTableColumnSortSpecs& s = specs->Specs[0];
            const bool asc = s.SortDirection != ImGuiSortDirection_Descending;
            std::stable_sort(rows.begin(), rows.end(), [&](const Student* a, const Student* b) {
                int cmp = 0;
                switch (s.ColumnUserID) {
                case 1: cmp = a->name().compare(b->name()); break;
                case 2: cmp = a->major().compare(b->major()); break;
                case 3: cmp = a->year() - b->year(); break;
                case 4:
                    cmp = static_cast<int>(u.registrations().countForStudent(a->id())) -
                          static_cast<int>(u.registrations().countForStudent(b->id()));
                    break;
                default: cmp = a->id().compare(b->id()); break;
                }
                return asc ? cmp < 0 : cmp > 0;
            });
        }
    }
    for (const Student* s : rows) {
        ImGui::PushID(s->id().c_str());
        ImGui::TableNextRow(ImGuiTableRowFlags_None, ui::rowHeight());
        ImGui::TableSetColumnIndex(0);
        const bool selected = selected_ == s->id();
        ImGui::PushFont(theme::fonts().bodyBold);
        if (ImGui::Selectable(s->id().c_str(), selected,
                              ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap,
                              ImVec2(0, ImGui::GetFrameHeight()))) {
            selected_ = s->id();
        }
        ImGui::PopFont();
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            openDialog(app, s->id());
        }
        ImGui::TableSetColumnIndex(1);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(s->name().c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::AlignTextToFramePadding();
        ui::textMuted(s->major().c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::AlignTextToFramePadding();
        ImGui::Text("%d", s->year());
        ImGui::TableSetColumnIndex(4);
        ImGui::AlignTextToFramePadding();
        ImGui::Text("%d", static_cast<int>(u.registrations().countForStudent(s->id())));
        ImGui::TableSetColumnIndex(5);
        if (s->isGroupMember()) {
            ui::centerY(ImGui::GetTextLineHeight());
            ui::badge("Group", col::accentSoft, col::accentText);
        }
        ImGui::PopID();
    }
    ImGui::EndTable();
    if (rows.empty()) {
        ui::emptyState(ICON_MAGNIFYING_GLASS, "No students match", "Try a different search or filter.");
    }
}

void StudentsPage::drawDetails(App& app) {
    University& u = app.university();
    const float w = ImGui::GetContentRegionAvail().x;
    const Student* s = selected_.empty() ? nullptr : u.students().find(selected_);
    ui::beginCard("##studentdetail", w, 20.0f);
    if (s == nullptr) {
        ui::emptyState(ICON_USER, "No student selected", "Pick a student in the table to see their courses and exams.");
        ui::endCard();
        return;
    }
    const std::string id = s->id();
    ui::avatar(ui::initials(s->name()).c_str(), s->isGroupMember() ? col::accent : IM_COL32(71, 85, 105, 255), 52);
    ImGui::SameLine(0, px(14));
    ImGui::BeginGroup();
    ui::heading(s->name().c_str());
    ImGui::PushFont(theme::fonts().caption);
    ui::textMuted(ui::format("%s  ·  %s  ·  Year %d", id.c_str(), s->major().c_str(), s->year()).c_str());
    ImGui::PopFont();
    if (s->isGroupMember()) {
        ui::badge(ICON_USER_GROUP "  Group member", col::accentSoft, col::accentText);
    }
    ImGui::EndGroup();
    ImGui::Dummy(ImVec2(0, px(4)));
    if (ui::button(ICON_PEN "  Edit")) {
        openDialog(app, id);
    }
    ImGui::SameLine();
    if (ui::button(ICON_TRASH_CAN "  Delete", ui::ButtonKind::GhostDanger)) {
        const std::size_t regs = u.registrations().countForStudent(id);
        app.confirm("Delete " + s->name() + "?",
                    "This removes " + id + " and their " + std::to_string(regs) +
                        " registration(s). Their exams stay, but the conflict graph will change.",
                    "Delete student", true, [this, &app, id] {
                        if (app.commit(app.university().removeStudent(id))) {
                            selected_.clear();
                        }
                    });
    }
    ui::separator(8, 8);

    // ---- courses ----
    const std::vector<std::string> courses = u.registrations().coursesOf(id);
    ui::sectionTitle(ui::format(ICON_BOOK "  Courses (%d)", static_cast<int>(courses.size())).c_str());
    if (courses.empty()) {
        ui::textMuted("Not registered in any course yet.");
    }
    for (const std::string& code : courses) {
        ImGui::PushID(code.c_str());
        ImGui::AlignTextToFramePadding();
        ImGui::PushFont(theme::fonts().bodyBold);
        ImGui::TextUnformatted(code.c_str());
        ImGui::PopFont();
        ImGui::SameLine(px(92));
        ImGui::AlignTextToFramePadding();
        ui::textMuted(u.courseTitle(code).c_str());
        ImGui::SameLine();
        ui::rightAlign(ImGui::GetFrameHeight());
        if (ui::iconButton("drop", ICON_XMARK, "Drop this registration")) {
            app.commit(u.dropRegistration(id, code));
        }
        ImGui::PopID();
    }
    ImGui::Dummy(ImVec2(0, px(4)));
    std::vector<std::string> available;
    std::vector<std::string> availableCodes;
    for (const Course* c : u.courses().all()) {
        if (!u.registrations().contains(id, c->code())) {
            available.push_back(c->code() + "  " + c->title());
            availableCodes.push_back(c->code());
        }
    }
    if (registerPick_ >= static_cast<int>(available.size())) {
        registerPick_ = -1;
    }
    const float regW = ui::buttonWidth(ICON_PLUS "  Register");
    common::searchableCombo("##registerpick", registerPick_, available, registerSearch_,
                            ImGui::GetContentRegionAvail().x - regW - px(10), "Register in a course...");
    ImGui::SameLine();
    ImGui::BeginDisabled(registerPick_ < 0);
    if (ui::primaryButton(ICON_PLUS "  Register") && registerPick_ >= 0) {
        app.commit(u.registerStudent(id, availableCodes[static_cast<std::size_t>(registerPick_)]));
        registerPick_ = -1;
    }
    ImGui::EndDisabled();
    ui::separator(10, 8);

    // ---- exams ----
    std::vector<const Exam*> exams = u.examsOfStudent(id);
    std::stable_sort(exams.begin(), exams.end(), [&](const Exam* a, const Exam* b) {
        const int sa = u.timetable().slotOf(a->id());
        const int sb = u.timetable().slotOf(b->id());
        return (sa < 0 ? 1000 : sa) < (sb < 0 ? 1000 : sb);
    });
    ui::sectionTitle(ICON_CALENDAR_DAYS "  Exam timetable", "From the university timetable (Timetable page).");
    if (exams.empty()) {
        ui::textMuted("No exams - register the student in a course that has an exam.");
    }
    std::map<int, int> perSlot;
    for (const Exam* e : exams) {
        perSlot[u.timetable().slotOf(e->id())]++;
    }
    for (const Exam* e : exams) {
        const int slot = u.timetable().slotOf(e->id());
        ImGui::PushID(e->id().c_str());
        ui::slotChip(slot, nullptr, true);
        ImGui::SameLine(0, px(10));
        ImGui::BeginGroup();
        ImGui::PushFont(theme::fonts().bodyBold);
        ImGui::TextUnformatted((e->courseCode() + "  " + u.courseTitle(e->courseCode())).c_str());
        ImGui::PopFont();
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted(slot >= 0 ? app.slotLabel(slot).c_str() : "Not scheduled yet");
        ImGui::PopFont();
        ImGui::EndGroup();
        if (slot >= 0 && perSlot[slot] > 1) {
            ImGui::SameLine();
            ui::badge("CLASH", col::dangerSoft, col::dangerText);
        }
        ImGui::PopID();
    }
    ui::endCard();
}

void StudentsPage::openDialog(App& app, const std::string& editId) {
    const University& u = app.university();
    editing_ = !editId.empty();
    formError_.clear();
    if (editing_) {
        const Student* s = u.students().find(editId);
        if (s == nullptr) {
            return;
        }
        formId_ = s->id();
        formName_ = s->name();
        formMajor_ = s->major();
        formYear_ = s->year();
    } else {
        formId_ = u.suggestStudentId();
        formName_.clear();
        formMajor_.clear();
        formYear_ = 1;
    }
    dialogRequested_ = true;
}

void StudentsPage::drawDialog(App& app) {
    if (dialogRequested_) {
        ImGui::OpenPopup("##studentdialog");
        dialogRequested_ = false;
    }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(26), px(22)));
    if (ImGui::BeginPopupModal("##studentdialog", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove)) {
        University& u = app.university();
        ui::heading(editing_ ? ICON_PEN "  Edit student" : ICON_USER_PLUS "  Add a student");
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted(editing_ ? "The ID cannot change; registrations stay attached to it."
                               : "The ID is suggested automatically - you can change it.");
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(px(460), px(6)));
        const float half = (px(460) - px(12)) * 0.5f;
        const float rowY = ImGui::GetCursorPosY();
        ImGui::BeginGroup();
        ImGui::BeginDisabled(editing_);
        ui::fieldText("Student ID", "##id", formId_, "S1234", half);
        ImGui::EndDisabled();
        ImGui::EndGroup();
        ui::sameLineTop(rowY, px(12));
        ImGui::BeginGroup();
        ui::fieldInt("Year (1-6)", "##year", formYear_, Student::kMinYear, Student::kMaxYear, half);
        ImGui::EndGroup();
        ImGui::Dummy(ImVec2(0, px(4)));
        if (ImGui::IsWindowAppearing()) {
            ImGui::SetKeyboardFocusHere(0);
        }
        ui::fieldText("Full name", "##name", formName_, "e.g. Lina Haddad", px(460));
        ImGui::Dummy(ImVec2(0, px(4)));
        ui::fieldText("Major", "##major", formMajor_, "e.g. Computer Engineering", px(460));
        ui::fieldError(formError_);
        ImGui::Dummy(ImVec2(0, px(10)));
        const char* saveLabel = editing_ ? ICON_CHECK "  Save changes" : ICON_PLUS "  Add student";
        ui::rightAlign(ui::buttonWidth("Cancel") + ui::buttonWidth(saveLabel) + px(10));
        if (ui::button("Cancel")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ui::primaryButton(saveLabel) || ImGui::IsKeyPressed(ImGuiKey_Enter)) {
            try {
                const Student* existing = u.students().find(text::normalizeId(formId_));
                const Student student(formId_, text::trim(formName_), text::trim(formMajor_), formYear_,
                                      editing_ && existing != nullptr && existing->isGroupMember());
                const OpResult r = editing_ ? u.updateStudent(student) : u.addStudent(student);
                if (!r.ok) {
                    formError_ = r.message;
                } else {
                    app.commit(r);
                    selected_ = student.id();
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
