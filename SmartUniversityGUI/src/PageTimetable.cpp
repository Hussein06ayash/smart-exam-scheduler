// TimetablePage - generate the timetable, view it, move exams safely and change the calendar settings.
#include "DateTime.h"
#include "Icons.h"
#include "Pages.h"
#include "TextUtils.h"
#include "Theme.h"
#include "Widgets.h"
#include "misc/cpp/imgui_stdlib.h"

#include <algorithm>

using theme::px;
namespace col = theme::color;

const char* TimetablePage::subtitle() const { return "Greedy graph coloring turns the conflict graph into a clash-free exam timetable"; }
const char* TimetablePage::icon() const { return ICON_CALENDAR_DAYS; }

void TimetablePage::prepareTourView(App& app, int view) {
    tab_ = view == 0 ? 0 : (view == 1 ? 3 : 4);
    const std::vector<std::string> ids = app.university().exams().keys();
    const auto it = std::find(ids.begin(), ids.end(), "EX-COE546");
    movePick_ = it == ids.end() ? 0 : static_cast<int>(it - ids.begin());
}

void TimetablePage::draw(App& app) {
    drawGenerate(app);
    ImGui::Dummy(ImVec2(0, px(4)));
    ui::segmented("##tttabs", {"Calendar", "By slot", "Student view", "Move an exam", "Settings"}, tab_);
    ImGui::Dummy(ImVec2(0, px(4)));
    switch (tab_) {
    case 1: drawList(app); break;
    case 2: drawStudentView(app); break;
    case 3: drawMove(app); break;
    case 4: drawSettings(app); break;
    default:
        ui::beginCard("##calendarcard", 0.0f, 18.0f);
        ui::sectionTitle(ICON_CALENDAR_DAYS "  Calendar", "Each column is an exam period; each cell is one time slot (one color of the graph). Hover an exam for details.");
        common::calendar(app, app.university().timetable(), false, false);
        ui::endCard();
        break;
    }
}

void TimetablePage::drawGenerate(App& app) {
    University& u = app.university();
    const ConflictGraph& g = app.graph();
    const TimetableStatus& st = app.status();
    const bool generated = !u.timetable().empty();
    ui::beginCard("##generate", 0.0f, 18.0f);
    const float avail = ImGui::GetContentRegionAvail().x;
    const float leftW = avail * 0.50f;

    ImGui::BeginGroup();
    ImGui::PushItemWidth(leftW);
    ui::sectionTitle(ICON_WAND_MAGIC_SPARKLES "  Generate the timetable");
    ui::label("Exam order (coloring strategy)");
    const std::vector<std::string> names = common::strategyNames();
    if (ui::beginCombo("##strategy", names[static_cast<std::size_t>(strategy_)].c_str(), leftW)) {
        for (std::size_t i = 0; i < names.size(); ++i) {
            if (ImGui::Selectable(names[i].c_str(), static_cast<int>(i) == strategy_)) {
                strategy_ = static_cast<int>(i);
            }
        }
        ImGui::EndCombo();
    }
    const std::unique_ptr<ColoringStrategy> strategy = StrategyFactory::create(common::strategyAt(strategy_));
    ImGui::PushFont(theme::fonts().caption);
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + leftW);
    ui::textMuted(strategy->description().c_str());
    ImGui::PopTextWrapPos();
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, px(4)));
    if (ui::primaryButton(generated ? ICON_ARROWS_ROTATE "  Regenerate timetable" : ICON_WAND_MAGIC_SPARKLES "  Generate timetable")) {
        if (g.empty()) {
            app.notify(ToastKind::Warning, "There are no exams to schedule yet.");
        } else {
            const ConflictGraph graph = g;
            const ColoringResult result = Scheduler::run(common::strategyAt(strategy_), graph, app.coloringOptions(u.timetable().config()));
            u.applyColoring(graph, result);
            app.changed(ui::format("Colored %d exams (%d conflicts) with %s: %d time slots, lower bound %d.",
                                   graph.vertexCount(), graph.edgeCount(), result.strategyName.c_str(),
                                   result.colorsUsed, graph.lowerBound()));
        }
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(!generated);
    if (ui::button(ICON_CALENDAR_XMARK "  Clear", ui::ButtonKind::GhostDanger)) {
        app.confirm("Clear the timetable?",
                    "Every exam loses its slot (the settings are kept). You can generate it again at any time.",
                    "Clear timetable", true, [&app] {
                        app.university().timetable().clearAssignments();
                        app.changed("Timetable cleared - timetable.json now has no slots.");
                    });
    }
    ImGui::EndDisabled();
    ImGui::PopItemWidth();
    ImGui::EndGroup();

    // ---- result numbers ----
    ImGui::SameLine(0, px(28));
    ImGui::BeginGroup();
    const float boxW = (ImGui::GetContentRegionAvail().x - px(30)) / 4.0f;
    auto stat = [&](const char* id, const char* label, const std::string& value, const char* note, ImU32 color) {
        ImGui::BeginGroup();
        ImGui::PushID(id);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + boxW, p.y + px(96)), col::surfaceAlt, px(10));
        ImGui::GetWindowDrawList()->AddRect(p, ImVec2(p.x + boxW, p.y + px(96)), col::border, px(10));
        ImGui::SetCursorScreenPos(ImVec2(p.x + px(14), p.y + px(12)));
        ImGui::BeginGroup();
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted(label);
        ImGui::PopFont();
        ImGui::PushFont(theme::fonts().number);
        ui::textColored(color, value.c_str());
        ImGui::PopFont();
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted(note);
        ImGui::PopFont();
        ImGui::EndGroup();
        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy(ImVec2(boxW, px(96)));
        ImGui::PopID();
        ImGui::EndGroup();
    };
    const bool optimal = generated && u.timetable().slotsUsed() == g.lowerBound();
    stat("slots", "Time slots", generated ? std::to_string(st.slotsUsed) : "-", optimal ? "optimal (= lower bound)" : "colors used",
         optimal ? col::successText : col::text);
    ImGui::SameLine(0, px(10));
    stat("bound", "Lower bound", std::to_string(g.lowerBound()), "fewest possible", col::text);
    ImGui::SameLine(0, px(10));
    stat("days", "Exam days", generated ? std::to_string(st.daysUsed) : "-",
         ui::format("%d periods per day", u.timetable().config().periodsPerDay()).c_str(), col::text);
    ImGui::SameLine(0, px(10));
    stat("clashes", "Clashes", generated ? std::to_string(st.clashes.size()) : "-",
         generated && st.isValid() ? "valid timetable" : (generated ? "regenerate!" : "not generated"),
         generated && !st.isValid() ? col::danger : col::text);
    ImGui::Dummy(ImVec2(0, px(2)));
    ImGui::PushFont(theme::fonts().caption);
    if (generated) {
        // "2026-12-03T20:02:28Z" -> "Thu 03 Dec 2026, 20:02 UTC"
        std::string when = u.timetable().generatedAt();
        Date d;
        if (when.size() >= 16 && Date::tryParse(when.substr(0, 10), d)) {
            when = d.prettyWithYear() + ", " + when.substr(11, 5) + " UTC";
        }
        ui::textMuted(ui::format("Last generated with %s  ·  %s", u.timetable().strategy().c_str(), when.c_str()).c_str());
    } else {
        ui::textMuted("Not generated yet - pick a strategy and press Generate.");
    }
    ImGui::PopFont();
    ImGui::EndGroup();
    ui::endCard();
}

void TimetablePage::drawList(App& app) {
    University& u = app.university();
    const Timetable& tt = u.timetable();
    if (tt.empty()) {
        ui::beginCard("##listempty", 0.0f);
        ui::emptyState(ICON_LIST, "No timetable yet", "Generate it first.");
        ui::endCard();
        return;
    }
    const std::map<int, std::vector<std::string>> bySlot = tt.examsBySlot();
    const int columns = ImGui::GetContentRegionAvail().x > px(1000) ? 3 : 2;
    const float w = ui::columnWidth(columns, px(14));
    int i = 0;
    for (const auto& entry : bySlot) {
        if (i % columns != 0) {
            ImGui::SameLine(0, px(14));
        }
        ++i;
        const int slot = entry.first;
        ui::beginCard(ui::format("##slot%d", slot).c_str(), w, 16.0f);
        ui::slotChip(slot);
        ImGui::SameLine(0, px(10));
        ImGui::BeginGroup();
        ui::textBold(tt.config().slotInfo(slot).date.pretty().c_str());
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted((tt.config().slotInfo(slot).period.label() + ui::format("  ·  day %d", tt.config().slotInfo(slot).dayIndex + 1)).c_str());
        ImGui::PopFont();
        ImGui::EndGroup();
        ui::separator(4, 4);
        int students = 0;
        for (const std::string& examId : entry.second) {
            const Exam* e = u.exams().find(examId);
            const int n = static_cast<int>(u.studentsOfExam(examId).size());
            students += n;
            ImGui::PushID(examId.c_str());
            ui::dot(theme::slotColor(slot), 4.0f);
            ImGui::SameLine(0, px(8));
            ui::textBold(e != nullptr ? e->courseCode().c_str() : examId.c_str());
            ImGui::SameLine(0, px(8));
            ui::textMuted(e != nullptr ? u.courseTitle(e->courseCode()).c_str() : "");
            ImGui::SameLine();
            const std::string count = ui::format("%d " ICON_USERS, n);
            ui::rightAlign(ImGui::CalcTextSize(count.c_str()).x);
            ui::textMuted(count.c_str());
            ImGui::PopID();
        }
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted(ui::format("%d exams, %d students sitting", static_cast<int>(entry.second.size()), students).c_str());
        ImGui::PopFont();
        ui::endCard();
    }
}

void TimetablePage::drawStudentView(App& app) {
    University& u = app.university();
    ui::beginCard("##studentview", 0.0f, 18.0f);
    ui::sectionTitle(ICON_USER "  One student's exams", "Every student's exams are a clique in the graph, so they always land in different slots.");
    std::vector<std::string> labels, ids;
    for (const Student* s : u.students().all()) {
        labels.push_back(s->id() + "  " + s->name() + (s->isGroupMember() ? "  (our group)" : ""));
        ids.push_back(s->id());
    }
    if (ids.empty()) {
        ui::textMuted("No students yet.");
        ui::endCard();
        return;
    }
    studentPick_ = std::clamp(studentPick_, 0, static_cast<int>(ids.size()) - 1);
    static std::string filter;
    common::searchableCombo("##studentpick", studentPick_, labels, filter, px(420), "Choose a student...");
    ImGui::Dummy(ImVec2(0, px(8)));
    const std::string id = ids[static_cast<std::size_t>(studentPick_)];
    std::vector<const Exam*> exams = u.examsOfStudent(id);
    std::stable_sort(exams.begin(), exams.end(), [&](const Exam* a, const Exam* b) {
        const int sa = u.timetable().slotOf(a->id());
        const int sb = u.timetable().slotOf(b->id());
        return (sa < 0 ? 1000 : sa) < (sb < 0 ? 1000 : sb);
    });
    std::map<int, int> perDay;
    for (const Exam* e : exams) {
        const int slot = u.timetable().slotOf(e->id());
        if (slot >= 0) {
            perDay[u.timetable().config().slotInfo(slot).dayIndex]++;
        }
    }
    int busyDays = 0;
    for (const auto& d : perDay) {
        busyDays += d.second > 1 ? 1 : 0;
    }
    ui::textBold(app.studentName(id).c_str());
    ImGui::SameLine(0, px(10));
    ui::textMuted(ui::format("%d exams on %d day(s)%s", static_cast<int>(exams.size()), static_cast<int>(perDay.size()),
                             busyDays > 0 ? ui::format(", %d day(s) with two or more", busyDays).c_str() : "")
                      .c_str());
    ImGui::Dummy(ImVec2(0, px(6)));
    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_PadOuterX;
    if (ImGui::BeginTable("##studentexams", 4, flags)) {
        ImGui::TableSetupColumn("Slot", ImGuiTableColumnFlags_WidthFixed, px(70));
        ImGui::TableSetupColumn("When", ImGuiTableColumnFlags_WidthStretch, 1.6f);
        ImGui::TableSetupColumn("Exam", ImGuiTableColumnFlags_WidthStretch, 2.4f);
        ImGui::TableSetupColumn("Official date", ImGuiTableColumnFlags_WidthStretch, 1.6f);
        ui::tableHeaderRow();
        for (const Exam* e : exams) {
            const int slot = u.timetable().slotOf(e->id());
            ImGui::TableNextRow(ImGuiTableRowFlags_None, ui::rowHeight());
            ImGui::TableSetColumnIndex(0);
            ui::centerY(ImGui::GetTextLineHeight());
            ui::slotChip(slot, nullptr, true);
            ImGui::TableSetColumnIndex(1);
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(app.slotLabel(slot).c_str());
            ImGui::TableSetColumnIndex(2);
            ImGui::AlignTextToFramePadding();
            ui::textBold(e->courseCode().c_str());
            ImGui::SameLine(0, px(8));
            ui::textMuted(u.courseTitle(e->courseCode()).c_str());
            ImGui::TableSetColumnIndex(3);
            ImGui::AlignTextToFramePadding();
            ui::textMuted(e->hasOfficialSlot() ? e->officialSlot().label().c_str() : "-");
        }
        ImGui::EndTable();
    }
    ui::endCard();
}

void TimetablePage::drawMove(App& app) {
    University& u = app.university();
    Timetable& tt = u.timetable();
    ui::beginCard("##move", 0.0f, 18.0f);
    ui::sectionTitle(ICON_RIGHT_LEFT "  Move an exam by hand",
                     "Pick an exam, then click a free slot. Slots holding a conflicting exam are blocked, so a manual move can never create a clash.");
    if (tt.empty()) {
        ui::callout(ICON_HOURGLASS_HALF, col::warning, col::warningSoft, "Generate the timetable first.");
        ui::endCard();
        return;
    }
    const std::vector<std::string> ids = u.exams().keys();
    std::vector<std::string> labels;
    for (const std::string& id : ids) {
        const int s = tt.slotOf(id);
        labels.push_back(u.examLabel(id) + (s >= 0 ? ui::format("   (S%d)", s + 1) : std::string("   (not scheduled)")));
    }
    movePick_ = std::clamp(movePick_, 0, static_cast<int>(ids.size()) - 1);
    static std::string filter;
    common::searchableCombo("##movepick", movePick_, labels, filter, px(480), "Choose an exam...");
    ImGui::Dummy(ImVec2(0, px(8)));
    const std::string examId = ids[static_cast<std::size_t>(movePick_)];
    const int current = tt.slotOf(examId);
    const int lastSlot = std::max(tt.highestSlot() + 1, current);
    const std::map<int, std::vector<std::string>> bySlot = tt.examsBySlot();
    const int cap = tt.config().maxExamsPerSlot();
    const int columns = std::max(2, static_cast<int>(ImGui::GetContentRegionAvail().x / px(250)));
    const float w = ui::columnWidth(columns, px(12));
    const float h = px(104);
    int requested = -1;
    for (int s = 0; s <= lastSlot; ++s) {
        if (s % columns != 0) {
            ImGui::SameLine(0, px(12));
        }
        const std::vector<std::string> blocking = u.examsBlockingSlot(examId, s);
        const auto it = bySlot.find(s);
        const int load = it == bySlot.end() ? 0 : static_cast<int>(it->second.size());
        const bool full = cap > 0 && load >= cap && s != current;
        const bool isCurrent = s == current;
        const bool blocked = !blocking.empty();
        const bool allowed = !isCurrent && !blocked && !full;
        ImGui::PushID(s);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const bool clicked = ImGui::InvisibleButton("##tile", ImVec2(w, h));
        const bool hovered = ImGui::IsItemHovered();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImU32 bg = col::surface, border = col::border;
        if (isCurrent) {
            bg = col::accentSoft;
            border = col::accent;
        } else if (blocked || full) {
            bg = col::surfaceAlt;
        } else if (hovered) {
            bg = col::successSoft;
            border = col::success;
        }
        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), bg, px(10));
        dl->AddRect(p, ImVec2(p.x + w, p.y + h), border, px(10), 0, isCurrent || (hovered && allowed) ? px(2) : px(1));
        ImGui::SetCursorScreenPos(ImVec2(p.x + px(12), p.y + px(10)));
        ImGui::BeginGroup();
        ui::slotChip(s, nullptr, true);
        ImGui::SameLine(0, px(8));
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted(tt.config().slotInfo(s).label().c_str());
        ImGui::PopFont();
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + w - px(24));
        ImGui::PushFont(theme::fonts().captionBold);
        if (isCurrent) {
            ui::textColored(col::accentText, ICON_CIRCLE_CHECK "  Current slot");
        } else if (blocked) {
            ui::textColored(col::dangerText, ICON_BAN "  Blocked - shares students with");
        } else if (full) {
            ui::textColored(col::warningText, ICON_BAN "  Full (room capacity)");
        } else {
            ui::textColored(col::successText, s == lastSlot && load == 0 ? ICON_PLUS "  Open a new slot here" : ICON_CHECK "  Free - no shared students");
        }
        ImGui::PopFont();
        ImGui::PushFont(theme::fonts().caption);
        if (blocked) {
            std::vector<std::string> codes;
            for (const std::string& b : blocking) {
                const Exam* e = u.exams().find(b);
                codes.push_back(e != nullptr ? e->courseCode() : b);
            }
            ui::textMuted(text::join(codes, ", ").c_str());
        } else {
            ui::textMuted(ui::format("%d exam%s in this slot", load, load == 1 ? "" : "s").c_str());
        }
        ImGui::PopFont();
        ImGui::PopTextWrapPos();
        ImGui::EndGroup();
        ImGui::SetCursorScreenPos(p);
        ImGui::Dummy(ImVec2(w, h));
        if (hovered && allowed) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        }
        if (clicked && allowed) {
            requested = s;
        }
        ImGui::PopID();
    }
    if (requested >= 0) {
        app.commit(u.moveExam(examId, requested));
    }
    ui::endCard();
}

void TimetablePage::loadSettings(App& app) {
    const TimetableConfig& cfg = app.university().timetable().config();
    startDate_ = cfg.startDate().iso();
    periods_.clear();
    for (const Period& p : cfg.periods()) {
        periods_.push_back({timeutil::formatClock(p.startMinutes), timeutil::formatClock(p.endMinutes)});
    }
    for (int d = 0; d < 7; ++d) {
        excluded_[d] = cfg.excludedWeekdays().count(d) > 0;
    }
    maxPerSlot_ = cfg.maxExamsPerSlot();
    settingsError_.clear();
    settingsRevision_ = app.revision();
}

void TimetablePage::drawSettings(App& app) {
    if (settingsRevision_ != app.revision()) {
        loadSettings(app);
    }
    University& u = app.university();
    ui::beginCard("##settings", 0.0f, 20.0f);
    ui::sectionTitle(ICON_SLIDERS "  Calendar settings",
                     "A slot number (a color) becomes a real date and time here: slots fill the periods of a day, then move to the next exam day.");
    const float colW = std::min(px(520), (ImGui::GetContentRegionAvail().x - px(30)) * 0.5f);
    const float topY = ImGui::GetCursorPosY();
    ImGui::BeginGroup();
    ui::fieldText("First exam day (YYYY-MM-DD)", "##start", startDate_, "2026-12-09", colW);
    Date parsed;
    ImGui::PushFont(theme::fonts().caption);
    if (Date::tryParse(text::trim(startDate_), parsed)) {
        ui::textMuted(parsed.prettyWithYear().c_str());
    } else {
        ui::textColored(col::dangerText, "Not a valid date yet");
    }
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, px(8)));
    ui::label("Exam periods in a day");
    int removeAt = -1;
    for (std::size_t i = 0; i < periods_.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        ImGui::AlignTextToFramePadding();
        ui::textMuted(ui::format("Period %d", static_cast<int>(i) + 1).c_str());
        ImGui::SameLine(px(90));
        ImGui::PushStyleColor(ImGuiCol_Border, col::borderStrong);
        ImGui::SetNextItemWidth(px(90));
        ImGui::InputTextWithHint("##from", "09:00", &periods_[i].first);
        ImGui::SameLine();
        ui::textMuted("to");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(px(90));
        ImGui::InputTextWithHint("##to", "11:00", &periods_[i].second);
        ImGui::PopStyleColor();
        ImGui::SameLine();
        if (periods_.size() > 1 && ui::iconButton("remove", ICON_XMARK, "Remove this period")) {
            removeAt = static_cast<int>(i);
        }
        ImGui::PopID();
    }
    if (removeAt >= 0) {
        periods_.erase(periods_.begin() + removeAt);
    }
    if (periods_.size() < 6 && ui::button(ICON_PLUS "  Add period", ui::ButtonKind::Ghost)) {
        periods_.push_back({"18:00", "20:00"});
    }
    ImGui::EndGroup();

    ui::sameLineTop(topY, px(30));
    ImGui::BeginGroup();
    ui::label("Days without exams");
    static const int order[] = {1, 2, 3, 4, 5, 6, 0}; // Monday first
    for (int i = 0; i < 7; ++i) {
        const int d = order[i];
        if (i > 0) {
            ImGui::SameLine(0, px(10));
        }
        ImGui::Checkbox(timeutil::weekdayShortName(d), &excluded_[d]);
    }
    ImGui::Dummy(ImVec2(0, px(8)));
    ui::fieldInt("Maximum exams in one slot (0 = unlimited)", "##cap", maxPerSlot_, 0, 50, colW);
    ImGui::PushFont(theme::fonts().caption);
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + colW);
    ui::textMuted("Acts like room capacity: when a slot is full, the greedy algorithm skips it and the timetable may need more slots.");
    ImGui::PopTextWrapPos();
    ImGui::PopFont();
    ImGui::EndGroup();

    ui::fieldError(settingsError_);
    ImGui::Dummy(ImVec2(0, px(10)));
    if (ui::primaryButton(ICON_FLOPPY_DISK "  Save settings")) {
        TimetableConfig cfg = u.timetable().config();
        std::string error;
        Date start;
        std::vector<Period> periods;
        bool ok = Date::tryParse(text::trim(startDate_), start);
        if (!ok) {
            error = "The first exam day must look like 2026-12-09.";
        }
        for (std::size_t i = 0; ok && i < periods_.size(); ++i) {
            Period p;
            if (!timeutil::tryParseClock(text::trim(periods_[i].first), p.startMinutes) ||
                !timeutil::tryParseClock(text::trim(periods_[i].second), p.endMinutes)) {
                ok = false;
                error = ui::format("Period %d: times must look like 09:00.", static_cast<int>(i) + 1);
            }
            periods.push_back(p);
        }
        std::set<int> days;
        for (int d = 0; d < 7; ++d) {
            if (excluded_[d]) {
                days.insert(d);
            }
        }
        if (ok) {
            cfg.setStartDate(start);
            ok = cfg.setPeriods(periods, error) && cfg.setExcludedWeekdays(days, error);
        }
        if (ok) {
            cfg.setMaxExamsPerSlot(maxPerSlot_);
            u.timetable().config() = cfg;
            settingsError_.clear();
            app.changed("Settings saved - every slot now maps to the new dates and times.");
        } else {
            settingsError_ = error;
        }
    }
    ImGui::SameLine();
    if (ui::button(ICON_ROTATE_LEFT "  Undo changes", ui::ButtonKind::Ghost)) {
        loadSettings(app);
    }
    ui::separator(10, 8);
    ui::label("Preview with the saved settings");
    const TimetableConfig& cfg = u.timetable().config();
    for (int s = 0; s < std::max(4, std::min(9, u.timetable().highestSlot() + 1)); ++s) {
        if (s % 3 != 0) {
            ImGui::SameLine(0, px(18));
        }
        ui::slotChip(s, nullptr, true);
        ImGui::SameLine(0, px(6));
        ImGui::PushFont(theme::fonts().caption);
        ui::textMuted(cfg.slotInfo(s).label().c_str());
        ImGui::PopFont();
    }
    ui::endCard();
}
