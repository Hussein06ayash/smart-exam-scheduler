// ExamsPage - every exam (a vertex of the conflict graph) with its official date and its slot.
#include "DateTime.h"
#include "Icons.h"
#include "Pages.h"
#include "TextUtils.h"
#include "Theme.h"
#include "Widgets.h"

#include <algorithm>

using theme::px;
namespace col = theme::color;

namespace {
const ExamType kTypes[] = {ExamType::Final, ExamType::Midterm, ExamType::Makeup};
}

const char* ExamsPage::subtitle() const { return "Every exam is a vertex of the conflict graph - durations, official dates and slots"; }
const char* ExamsPage::icon() const { return ICON_FILE_LINES; }

void ExamsPage::prepareTourView(App& app, int view) {
    search_.clear();
    if (view == 1) {
        openDialog(app, "EX-COE418");
    }
}

void ExamsPage::openDialog(App& app, const std::string& editId) {
    const University& u = app.university();
    const std::vector<std::string> codes = u.courses().keys();
    editing_ = !editId.empty();
    formError_.clear();
    if (editing_) {
        const Exam* e = u.exams().find(editId);
        if (e == nullptr) {
            return;
        }
        formId_ = e->id();
        const auto it = std::find(codes.begin(), codes.end(), e->courseCode());
        formCourse_ = it == codes.end() ? 0 : static_cast<int>(it - codes.begin());
        formType_ = e->type() == ExamType::Midterm ? 1 : (e->type() == ExamType::Makeup ? 2 : 0);
        formDuration_ = e->durationMinutes();
        formOfficial_ = e->hasOfficialSlot();
        if (formOfficial_) {
            formDate_ = e->officialSlot().date.iso();
            formStart_ = timeutil::formatClock(e->officialSlot().startMinutes);
            formEnd_ = timeutil::formatClock(e->officialSlot().endMinutes);
        } else {
            formDate_.clear();
            formStart_.clear();
            formEnd_.clear();
        }
    } else {
        formCourse_ = 0;
        formType_ = 0;
        formDuration_ = 120;
        formOfficial_ = false;
        formDate_.clear();
        formStart_ = "09:00";
        formEnd_ = "11:00";
        formId_ = codes.empty() ? std::string() : u.suggestExamId(codes.front(), ExamType::Final);
    }
    dialogRequested_ = true;
}

void ExamsPage::draw(App& app) {
    University& u = app.university();
    ui::searchBox("##search", search_, "Search by exam, course or title", px(340));
    ImGui::SameLine();
    const char* addLabel = ICON_PLUS "  Add exam";
    ui::rightAlign(ui::buttonWidth(addLabel));
    ImGui::BeginDisabled(u.courses().empty());
    if (ui::primaryButton(addLabel)) {
        openDialog(app, "");
    }
    ImGui::EndDisabled();
    ImGui::Dummy(ImVec2(0, px(4)));

    const float height = std::max(px(460), ImGui::GetContentRegionAvail().y - px(34));
    ui::beginCard("##examstable", 0.0f, 6.0f);
    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_Sortable | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_PadOuterX;
    std::vector<const Exam*> rows = u.exams().where([&](const Exam& e) {
        return search_.empty() || text::containsIgnoreCase(e.id(), search_) ||
               text::containsIgnoreCase(e.courseCode(), search_) ||
               text::containsIgnoreCase(u.courseTitle(e.courseCode()), search_);
    });
    if (ImGui::BeginTable("##exams", 9, flags, ImVec2(0, height - px(14)))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Exam", ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_WidthFixed, px(112), 0);
        ImGui::TableSetupColumn("Course", ImGuiTableColumnFlags_WidthStretch, 2.4f, 1);
        ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, px(70), 2);
        ImGui::TableSetupColumn("Length", ImGuiTableColumnFlags_WidthFixed, px(70), 3);
        ImGui::TableSetupColumn("Students", ImGuiTableColumnFlags_WidthFixed, px(74), 4);
        ImGui::TableSetupColumn("Official date", ImGuiTableColumnFlags_WidthStretch, 1.7f, 5);
        ImGui::TableSetupColumn("Scheduled slot", ImGuiTableColumnFlags_WidthStretch, 2.0f, 6);
        ImGui::TableSetupColumn("##actions", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort, px(76), 7);
        ImGui::TableSetupColumn("##pad", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort, px(2), 8);
        ui::tableHeaderRow();
        if (ImGuiTableSortSpecs* specs = ImGui::TableGetSortSpecs()) {
            if (specs->SpecsCount > 0) {
                const ImGuiTableColumnSortSpecs& s = specs->Specs[0];
                const bool asc = s.SortDirection != ImGuiSortDirection_Descending;
                std::stable_sort(rows.begin(), rows.end(), [&](const Exam* a, const Exam* b) {
                    int cmp = 0;
                    switch (s.ColumnUserID) {
                    case 1: cmp = a->courseCode().compare(b->courseCode()); break;
                    case 2: cmp = static_cast<int>(a->type()) - static_cast<int>(b->type()); break;
                    case 3: cmp = a->durationMinutes() - b->durationMinutes(); break;
                    case 4:
                        cmp = static_cast<int>(u.studentsOfExam(a->id()).size()) -
                              static_cast<int>(u.studentsOfExam(b->id()).size());
                        break;
                    case 5: {
                        const long long da = a->hasOfficialSlot() ? a->officialSlot().date.dayNumber() * 2000 + a->officialSlot().startMinutes : (1LL << 50);
                        const long long db = b->hasOfficialSlot() ? b->officialSlot().date.dayNumber() * 2000 + b->officialSlot().startMinutes : (1LL << 50);
                        cmp = da < db ? -1 : (da > db ? 1 : 0);
                        break;
                    }
                    case 6: {
                        const int sa = u.timetable().slotOf(a->id());
                        const int sb = u.timetable().slotOf(b->id());
                        cmp = (sa < 0 ? 1000 : sa) - (sb < 0 ? 1000 : sb);
                        break;
                    }
                    default: cmp = a->id().compare(b->id()); break;
                    }
                    return asc ? cmp < 0 : cmp > 0;
                });
            }
        }
        std::string editRequest, deleteRequest;
        for (const Exam* e : rows) {
            ImGui::PushID(e->id().c_str());
            ImGui::TableNextRow(ImGuiTableRowFlags_None, ui::rowHeight());
            ImGui::TableSetColumnIndex(0);
            ImGui::PushFont(theme::fonts().bodyBold);
            if (ImGui::Selectable(e->id().c_str(), selected_ == e->id(),
                                  ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap,
                                  ImVec2(0, ImGui::GetFrameHeight()))) {
                selected_ = e->id();
            }
            ImGui::PopFont();
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                editRequest = e->id();
            }
            ImGui::TableSetColumnIndex(1);
            ImGui::AlignTextToFramePadding();
            ImGui::PushFont(theme::fonts().bodyBold);
            ImGui::TextUnformatted(e->courseCode().c_str());
            ImGui::PopFont();
            ImGui::SameLine(0, px(8));
            ui::textMuted(u.courseTitle(e->courseCode()).c_str());
            ImGui::TableSetColumnIndex(2);
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(toString(e->type()).c_str());
            ImGui::TableSetColumnIndex(3);
            ImGui::AlignTextToFramePadding();
            ImGui::Text("%d min", e->durationMinutes());
            ImGui::TableSetColumnIndex(4);
            ImGui::AlignTextToFramePadding();
            ImGui::Text("%d", static_cast<int>(u.studentsOfExam(e->id()).size()));
            ImGui::TableSetColumnIndex(5);
            ImGui::AlignTextToFramePadding();
            if (e->hasOfficialSlot()) {
                ImGui::TextUnformatted(e->officialSlot().label().c_str());
            } else {
                ui::textColored(col::textFaint, "-");
            }
            ImGui::TableSetColumnIndex(6);
            const int slot = u.timetable().slotOf(e->id());
            ui::centerY(ImGui::GetTextLineHeight());
            ui::slotChip(slot, nullptr, true);
            ImGui::SameLine(0, px(8));
            ImGui::PushFont(theme::fonts().caption);
            ui::textMuted(slot >= 0 ? app.slotLabel(slot).c_str() : "not scheduled");
            ImGui::PopFont();
            ImGui::TableSetColumnIndex(7);
            if (ui::iconButton("edit", ICON_PEN, "Edit exam")) {
                editRequest = e->id();
            }
            ImGui::SameLine(0, px(4));
            if (ui::iconButton("delete", ICON_TRASH_CAN, "Delete exam")) {
                deleteRequest = e->id();
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
        if (!editRequest.empty()) {
            openDialog(app, editRequest);
        }
        if (!deleteRequest.empty()) {
            const std::string id = deleteRequest;
            app.confirm("Delete " + id + "?",
                        "The exam disappears from the conflict graph and from both timetables. "
                        "The course and its registrations stay.",
                        "Delete exam", true, [&app, id] { app.commit(app.university().removeExam(id)); });
        }
    }
    if (rows.empty()) {
        ui::emptyState(ICON_MAGNIFYING_GLASS, "No exams match", "Try a different search.");
    }
    ui::endCard();
    drawDialog(app);
}

void ExamsPage::drawDialog(App& app) {
    if (dialogRequested_) {
        ImGui::OpenPopup("##examdialog");
        dialogRequested_ = false;
    }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(26), px(22)));
    if (ImGui::BeginPopupModal("##examdialog", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove)) {
        University& u = app.university();
        const std::vector<std::string> codes = u.courses().keys();
        std::vector<std::string> courseLabels;
        for (const std::string& c : codes) {
            courseLabels.push_back(c + "  " + u.courseTitle(c));
        }
        ui::heading(editing_ ? ICON_PEN "  Edit exam" : ICON_PLUS "  Add an exam");
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted("Every student registered in the course sits this exam.");
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(px(480), px(6)));
        const float half = (px(480) - px(12)) * 0.5f;
        const int oldCourse = formCourse_;
        const int oldType = formType_;
        ui::fieldCombo("Course", "##course", formCourse_, courseLabels, px(480));
        ImGui::Dummy(ImVec2(0, px(4)));
        const float rowY = ImGui::GetCursorPosY();
        ImGui::BeginGroup();
        ui::fieldCombo("Type", "##type", formType_, {"Final", "Midterm", "Makeup"}, half);
        ImGui::EndGroup();
        ui::sameLineTop(rowY, px(12));
        ImGui::BeginGroup();
        ui::fieldInt("Duration (minutes)", "##duration", formDuration_, Exam::kMinDuration, Exam::kMaxDuration, half);
        ImGui::EndGroup();
        if (!editing_ && (oldCourse != formCourse_ || oldType != formType_) && !codes.empty()) {
            formId_ = u.suggestExamId(codes[static_cast<std::size_t>(formCourse_)], kTypes[formType_]);
        }
        ImGui::Dummy(ImVec2(0, px(4)));
        ImGui::BeginDisabled(editing_);
        ui::fieldText("Exam ID", "##examid", formId_, "EX-CS201", px(480));
        ImGui::EndDisabled();
        ImGui::Dummy(ImVec2(0, px(6)));
        ImGui::Checkbox("Official date published by the university", &formOfficial_);
        if (formOfficial_) {
            const float third = (px(480) - px(24)) / 3.0f;
            const float dateY = ImGui::GetCursorPosY();
            ImGui::BeginGroup();
            ui::fieldText("Date", "##date", formDate_, "2026-12-15", third);
            ImGui::EndGroup();
            ui::sameLineTop(dateY, px(12));
            ImGui::BeginGroup();
            ui::fieldText("Starts", "##start", formStart_, "09:00", third);
            ImGui::EndGroup();
            ui::sameLineTop(dateY, px(12));
            ImGui::BeginGroup();
            ui::fieldText("Ends", "##end", formEnd_, "11:00", third);
            ImGui::EndGroup();
        }
        ui::fieldError(formError_);
        ImGui::Dummy(ImVec2(0, px(10)));
        const char* saveLabel = editing_ ? ICON_CHECK "  Save changes" : ICON_PLUS "  Add exam";
        ui::rightAlign(ui::buttonWidth("Cancel") + ui::buttonWidth(saveLabel) + px(10));
        if (ui::button("Cancel")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ui::primaryButton(saveLabel) && !codes.empty()) {
            try {
                Exam exam(formId_, codes[static_cast<std::size_t>(formCourse_)], kTypes[formType_], formDuration_);
                if (formOfficial_) {
                    OfficialSlot slot;
                    if (!Date::tryParse(text::trim(formDate_), slot.date)) {
                        throw std::invalid_argument("Official date must look like 2026-12-15 (YYYY-MM-DD).");
                    }
                    if (!timeutil::tryParseClock(text::trim(formStart_), slot.startMinutes) ||
                        !timeutil::tryParseClock(text::trim(formEnd_), slot.endMinutes)) {
                        throw std::invalid_argument("Times must look like 09:00 (24-hour clock).");
                    }
                    exam.setOfficialSlot(slot);
                }
                const OpResult r = editing_ ? u.updateExam(exam) : u.addExam(exam);
                if (!r.ok) {
                    formError_ = r.message;
                } else {
                    app.commit(r);
                    selected_ = exam.id();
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
