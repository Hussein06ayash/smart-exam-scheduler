// DataFilesPage - the JSON files behind the program: view, reload, snapshot + compare, export, reset.
#include "GraphPicture.h"
#include "GroupPlanner.h"
#include "Icons.h"
#include "Pages.h"
#include "ReportBuilder.h"
#include "TextUtils.h"
#include "Theme.h"
#include "Widgets.h"
#include "misc/cpp/imgui_stdlib.h"

#include <algorithm>

using theme::px;
namespace col = theme::color;

const char* DataFilesPage::subtitle() const { return "Everything is stored in six JSON files - shared with the console program"; }
const char* DataFilesPage::icon() const { return ICON_DATABASE; }

namespace {

void exportGraph(App& app, bool group) {
    University& u = app.university();
    const ConflictGraph graph = group ? GroupPlanner(u).graph() : u.buildConflictGraph();
    const Timetable& tt = group ? u.groupTimetable() : u.timetable();
    if (graph.empty()) {
        app.notify(ToastKind::Warning, "Nothing to draw yet.");
        return;
    }
    GraphPictureSpec spec;
    spec.title = group ? "Our group - colored conflict graph" : "Whole university - colored conflict graph";
    spec.subtitle = "Exported from the Smart University Exam Scheduler GUI. Strategy: " +
                    (tt.strategy().empty() ? std::string("not generated") : tt.strategy());
    std::set<std::string> ours;
    for (const GroupExam& ge : GroupPlanner(u).groupExams()) {
        ours.insert(ge.examId);
    }
    for (int v = 0; v < graph.vertexCount(); ++v) {
        spec.slotOf.push_back(tt.slotOf(graph.examId(v)));
        spec.highlight.push_back(!group && ours.count(graph.examId(v)) > 0);
        if (group) {
            spec.nodeNotes.push_back(common::memberShortNames(app, u.studentsOfExam(graph.examId(v)), false));
        }
    }
    if (group) {
        for (const auto& e : graph.edges()) {
            spec.edgeLabels.push_back(common::memberShortNames(app, graph.sharedStudents(e.first, e.second), true));
        }
    }
    const std::string name = group ? "colored_graph_group.html" : "colored_graph_university.html";
    const std::filesystem::path file = app.store().directory() / name;
    if (app.readOnly()) {
        app.notify(ToastKind::Info, "Read-only mode: " + name + " was not written.");
        return;
    }
    std::string error;
    if (!GraphPicture::save(file, GraphPicture::html(graph, tt.config(), spec), error)) {
        app.notify(ToastKind::Error, "Could not save the picture: " + error);
        return;
    }
    app.notify(ToastKind::Success, "Saved " + name + " - opening it in your browser.");
    if (App::openWithSystem) {
        App::openWithSystem(app.store().absoluteDirectory() + "/" + name);
    }
}

} // namespace

void DataFilesPage::draw(App& app) {
    DataStore& store = app.store();
    const std::vector<FileInfo> files = store.describeFiles();
    selected_ = std::clamp(selected_, 0, std::max(0, static_cast<int>(files.size()) - 1));

    // ---- folder + actions ----
    ui::beginCard("##folder", 0.0f, 18.0f);
    ui::textColored(col::accent, ICON_FOLDER_OPEN);
    ImGui::SameLine(0, px(10));
    ImGui::BeginGroup();
    ui::textBold("Data folder");
    ImGui::PushFont(theme::fonts().caption);
    ui::textMuted(store.absoluteDirectory().c_str());
    ImGui::PopFont();
    ImGui::EndGroup();
    ImGui::SameLine();
    const char* openLabel = ICON_ARROW_UP_RIGHT_FROM_SQUARE "  Open folder";
    const char* reloadLabel = ICON_ARROWS_ROTATE "  Reload from disk";
    const char* saveLabel = ICON_FLOPPY_DISK "  Save now";
    ui::rightAlign(ui::buttonWidth(openLabel) + ui::buttonWidth(reloadLabel) + ui::buttonWidth(saveLabel) + px(20));
    ImGui::BeginDisabled(!App::openWithSystem);
    if (ui::button(openLabel)) {
        App::openWithSystem(store.absoluteDirectory());
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ui::button(reloadLabel)) {
        app.reloadFromDisk();
        loadedRevision_ = -1;
    }
    ImGui::SameLine();
    if (ui::primaryButton(saveLabel)) {
        if (app.save()) {
            app.notify(ToastKind::Success, "All six JSON files saved.");
        }
    }
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(6)));

    // ---- files + viewer ----
    const float avail = ImGui::GetContentRegionAvail().x;
    const float listW = std::max(px(360), avail * 0.32f);
    ImGui::BeginGroup();
    ui::beginCard("##files", listW, 14.0f);
    ui::sectionTitle(ICON_DATABASE "  Files");
    for (std::size_t i = 0; i < files.size(); ++i) {
        const FileInfo& f = files[i];
        ImGui::PushID(static_cast<int>(i));
        const bool selected = static_cast<int>(i) == selected_;
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float w = ImGui::GetContentRegionAvail().x;
        const float h = px(52);
        if (ImGui::InvisibleButton("##file", ImVec2(w, h))) {
            selected_ = static_cast<int>(i);
        }
        const bool hovered = ImGui::IsItemHovered();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        if (selected || hovered) {
            dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), selected ? col::accentSoft : col::surfaceAlt, px(8));
        }
        ImGui::PushFont(theme::fonts().heading);
        dl->AddText(ImVec2(p.x + px(12), p.y + px(15)), selected ? col::accent : col::textFaint, ICON_FILE_LINES);
        ImGui::PopFont();
        ImGui::PushFont(theme::fonts().bodyBold);
        dl->AddText(ImVec2(p.x + px(44), p.y + px(8)), col::text, f.name.c_str());
        ImGui::PopFont();
        ImGui::PushFont(theme::fonts().caption);
        const std::string meta = !f.exists ? std::string("missing")
                                           : ui::format("%.1f KB  ·  %s", static_cast<double>(f.bytes) / 1024.0,
                                                        f.records < 0 ? "unreadable" : ui::format("%d records", f.records).c_str());
        dl->AddText(ImVec2(p.x + px(44), p.y + px(28)), f.exists ? col::textMuted : col::dangerText, meta.c_str());
        ImGui::PopFont();
        if (hovered) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        }
        ImGui::PopID();
    }
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(6)));

    // ---- exports ----
    ui::beginCard("##exports", listW, 14.0f);
    ui::sectionTitle(ICON_FILE_EXPORT "  Export", "Files are written into the data folder.");
    if (ui::button(ICON_CIRCLE_NODES "  Colored graph - university (.html)", ui::ButtonKind::Secondary, ImVec2(-FLT_MIN, 0))) {
        exportGraph(app, false);
    }
    if (ui::button(ICON_USER_GROUP "  Colored graph - our group (.html)", ui::ButtonKind::Secondary, ImVec2(-FLT_MIN, 0))) {
        exportGraph(app, true);
    }
    if (ui::button(ICON_FILE_LINES "  Full conflict report (.txt)", ui::ButtonKind::Secondary, ImVec2(-FLT_MIN, 0))) {
        if (app.readOnly()) {
            app.notify(ToastKind::Info, "Read-only mode: the report was not written.");
        } else {
            try {
                store.writeText("conflict_report.txt", ReportBuilder::fullConflictReport(app.university()));
                app.notify(ToastKind::Success, "conflict_report.txt saved in the data folder.");
                if (App::openWithSystem) {
                    App::openWithSystem(store.absoluteDirectory() + "/conflict_report.txt");
                }
            } catch (const std::exception& error) {
                app.notify(ToastKind::Error, error.what());
            }
        }
    }
    ui::endCard();
    ImGui::EndGroup();

    ImGui::SameLine(0, px(16));
    ImGui::BeginGroup();
    ui::beginCard("##viewer", ImGui::GetContentRegionAvail().x, 14.0f);
    if (!files.empty()) {
        const FileInfo& f = files[static_cast<std::size_t>(selected_)];
        if (loadedRevision_ != app.revision() || loadedFile_ != selected_) {
            try {
                raw_ = f.exists ? store.readRaw(f.name) : std::string("(file does not exist yet)");
            } catch (const std::exception& error) {
                raw_ = std::string("Could not read the file: ") + error.what();
            }
            loadedRevision_ = app.revision();
            loadedFile_ = selected_;
        }
        ui::sectionTitle((std::string(ICON_FILE_LINES "  ") + f.name).c_str(),
                         "Read-only view of the file exactly as it is on disk (it is rewritten after every change).");
        ImGui::PushFont(theme::fonts().mono);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, col::surfaceAlt);
        ImGui::InputTextMultiline("##raw", &raw_, ImVec2(-FLT_MIN, px(560)), ImGuiInputTextFlags_ReadOnly);
        ImGui::PopStyleColor();
        ImGui::PopFont();
    }
    ui::endCard();
    ImGui::EndGroup();
    ImGui::Dummy(ImVec2(0, px(6)));

    // ---- before / after ----
    ui::beginCard("##snapshot", 0.0f, 18.0f);
    ui::sectionTitle(ICON_CLOCK_ROTATE_LEFT "  Before / after comparison",
                     "Take a snapshot, make some changes (anywhere in the program), then compare to see exactly which records changed in each file.");
    if (ui::button(ICON_CAMERA "  Take \"before\" snapshot")) {
        if (app.readOnly()) {
            app.notify(ToastKind::Info, "Read-only mode: no snapshot taken.");
        } else {
            try {
                store.takeSnapshot();
                showDiff_ = false;
                app.notify(ToastKind::Success, "Snapshot taken - now make your changes and press Compare.");
            } catch (const std::exception& error) {
                app.notify(ToastKind::Error, error.what());
            }
        }
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(!store.hasSnapshot());
    if (ui::primaryButton(ICON_CODE_BRANCH "  Compare with snapshot")) {
        try {
            diffs_ = store.compareWithSnapshot();
            showDiff_ = true;
        } catch (const std::exception& error) {
            app.notify(ToastKind::Error, error.what());
        }
    }
    ImGui::EndDisabled();
    ImGui::SameLine(0, px(14));
    ImGui::AlignTextToFramePadding();
    ui::textMuted(store.hasSnapshot() ? ("Snapshot taken at " + store.snapshotTakenAt()).c_str() : "No snapshot yet");
    if (showDiff_) {
        ImGui::Dummy(ImVec2(0, px(6)));
        const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp |
                                      ImGuiTableFlags_PadOuterX;
        if (ImGui::BeginTable("##diff", 5, flags)) {
            ImGui::TableSetupColumn("File", ImGuiTableColumnFlags_WidthStretch, 1.4f);
            ImGui::TableSetupColumn("Records", ImGuiTableColumnFlags_WidthStretch, 1.0f);
            ImGui::TableSetupColumn("Added", ImGuiTableColumnFlags_WidthStretch, 2.0f);
            ImGui::TableSetupColumn("Removed", ImGuiTableColumnFlags_WidthStretch, 2.0f);
            ImGui::TableSetupColumn("Changed", ImGuiTableColumnFlags_WidthStretch, 2.0f);
            ui::tableHeaderRow();
            for (const FileDiff& d : diffs_) {
                ImGui::TableNextRow(ImGuiTableRowFlags_None, ui::rowHeight());
                ImGui::TableSetColumnIndex(0);
                ImGui::AlignTextToFramePadding();
                ui::textBold(d.name.c_str());
                ImGui::TableSetColumnIndex(1);
                ImGui::AlignTextToFramePadding();
                ImGui::Text("%d -> %d", d.recordsBefore, d.recordsNow);
                const std::vector<std::string>* lists[] = {&d.added, &d.removed, &d.changed};
                const ImU32 colors[] = {col::successText, col::dangerText, col::warningText};
                for (int c = 0; c < 3; ++c) {
                    ImGui::TableSetColumnIndex(2 + c);
                    ImGui::AlignTextToFramePadding();
                    if (lists[c]->empty()) {
                        ui::textColored(col::textFaint, "-");
                    } else {
                        ImGui::PushTextWrapPos(0.0f);
                        ui::textColored(colors[c], text::join(*lists[c], ", ").c_str());
                        ImGui::PopTextWrapPos();
                    }
                }
            }
            ImGui::EndTable();
        }
    }
    ui::endCard();
    ImGui::Dummy(ImVec2(0, px(6)));

    // ---- danger zone ----
    ui::beginCard("##danger", 0.0f, 18.0f, theme::mix(col::dangerSoft, col::surface, 0.5f));
    ui::textColored(col::dangerText, ICON_TRIANGLE_EXCLAMATION);
    ImGui::SameLine(0, px(10));
    ImGui::BeginGroup();
    ui::textBold("Reset to the starter data");
    ImGui::PushFont(theme::fonts().caption);
    ui::textMuted("Replaces ALL students, courses, registrations, exams and both timetables with the built-in dataset.");
    ImGui::PopFont();
    ImGui::EndGroup();
    ImGui::SameLine();
    const char* resetLabel = ICON_ARROW_ROTATE_LEFT "  Reset data";
    ui::rightAlign(ui::buttonWidth(resetLabel));
    if (ui::dangerButton(resetLabel)) {
        app.confirm("Reset everything?",
                    "All current data is replaced by the starter dataset (30 students, 16 courses, our group with their real exams). "
                    "Take a snapshot first if you want to compare afterwards.",
                    "Reset data", true, [&app] { app.resetToStarterData(); });
    }
    ui::endCard();
}
