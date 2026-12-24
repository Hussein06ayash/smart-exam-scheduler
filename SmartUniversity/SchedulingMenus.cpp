// ConsoleApp - conflict detection, reports, and the timetable (greedy graph coloring).
#include "ConsoleApp.h"
#include "GroupPlanner.h"

#include "ReportBuilder.h"
#include "Scheduler.h"
#include "TablePrinter.h"
#include "TextUtils.h"

#include <ostream>
#include <set>

// ===========================================================================
// Conflict detection & reports
// ===========================================================================
void ConsoleApp::conflictsMenu() {
    for (;;) {
        const int choice = showMenu("CONFLICT DETECTION & REPORTS",
                                    {"Conflict graph summary (+ lower/upper bound on slots)",
                                     "All conflicting exam pairs (who causes each conflict)",
                                     "Conflict matrix", "Conflicts of one exam", "Student exam loads (busiest students)",
                                     "Check the current timetable for clashes",
                                     "Export the full conflict report to conflict_report.txt"});
        if (choice == 0) {
            return;
        }
        const ConflictGraph graph = university_.buildConflictGraph();
        switch (choice) {
        case 1: out_ << "\n" << ReportBuilder::graphSummary(university_, graph); break;
        case 2: out_ << "\n" << ReportBuilder::conflictList(university_, graph, 4); break;
        case 3: out_ << "\n" << ReportBuilder::conflictMatrix(graph); break;
        case 4:
            if (const Exam* e = pickExam("  Exam")) {
                out_ << "\n" << ReportBuilder::examConflicts(university_, graph, e->id());
            }
            break;
        case 5: out_ << "\n" << ReportBuilder::studentLoads(university_, 10); break;
        case 6:
            if (university_.timetable().empty()) {
                out_ << "\n  The timetable is empty - generate it first (menu 6 > 1).\n";
            } else {
                out_ << "\n" << ReportBuilder::statusReport(university_, university_.timetableStatus());
            }
            break;
        case 7:
            store_.writeText("conflict_report.txt", ReportBuilder::fullConflictReport(university_));
            out_ << "\n  Report written to " << store_.absoluteDirectory() << "/conflict_report.txt\n";
            break;
        default: break;
        }
        input_.pause();
    }
}

// ===========================================================================
// Timetable
// ===========================================================================
void ConsoleApp::timetableMenu() {
    for (;;) {
        const Timetable& tt = university_.timetable();
        const std::string status =
            tt.empty() ? "  No timetable yet."
                       : "  TOTAL TIME SLOTS: " + std::to_string(tt.slotsUsed()) + "  |  " + timetableStatusLine();
        const int choice = showMenu("TIMETABLE - GREEDY GRAPH COLORING",
                                    {"Generate the timetable (choose an exam ordering)",
                                     "Step-by-step coloring demo (see every decision)",
                                     "Compare all ordering strategies + random orders",
                                     "View timetable - grid by exam day", "View timetable - list by slot",
                                     "View one student's exam timetable", "Move an exam to another slot (conflict-checked)",
                                     "Settings (start date, periods, days off, max exams per slot)",
                                     "Clear the timetable", "Show the colored graph (picture)"},
                                    status);
        switch (choice) {
        case 0: return;
        case 1: generateTimetable(); break;
        case 2: stepByStepDemo(); break;
        case 3: compareStrategies(); break;
        case 4: out_ << "\n" << ReportBuilder::timetableGrid(university_, university_.timetable(), false); break;
        case 5: out_ << "\n" << ReportBuilder::timetableList(university_, university_.timetable()); break;
        case 6: viewStudentTimetable(); break;
        case 7: moveExamToSlot(); break;
        case 8: timetableSettings(); break;
        case 9: clearTimetable(); break;
        case 10: showColoredGraph(); break;
        default: break;
        }
        input_.pause();
    }
}

std::optional<StrategyId> ConsoleApp::askStrategy(StrategyId suggested) {
    out_ << "\n  Exam ordering (the greedy rule is always the same - only the ORDER changes):\n";
    for (StrategyId id : StrategyFactory::allIds()) {
        const auto algorithm = StrategyFactory::create(id);
        out_ << "    " << static_cast<int>(id) << "  " << algorithm->name() << "\n       "
             << algorithm->description() << "\n";
    }
    const int def = static_cast<int>(suggested);
    const std::optional<int> pick = input_.readInt(
        "  Choose 1-7 (Enter = " + std::to_string(def) + ", 0 = cancel): ", 0, 7, true);
    if (pick && *pick == 0) {
        return std::nullopt;
    }
    return static_cast<StrategyId>(pick.value_or(def));
}

ColoringOptions ConsoleApp::coloringOptions(const TimetableConfig& config) const {
    ColoringOptions options;
    options.maxExamsPerSlot = config.maxExamsPerSlot();
    options.periodsPerDay = config.periodsPerDay();
    options.randomSeed = 2026;
    options.randomTrials = 200;
    return options;
}

void ConsoleApp::generateTimetable() {
    printTitle("GENERATE THE EXAM TIMETABLE");
    const ConflictGraph graph = university_.buildConflictGraph();
    if (graph.empty()) {
        out_ << "  There are no exams to schedule yet.\n";
        return;
    }
    const std::optional<StrategyId> strategy = askStrategy(StrategyId::DSatur);
    if (!strategy) {
        return;
    }
    const ColoringResult result = Scheduler::run(*strategy, graph, coloringOptions(university_.timetable().config()));
    university_.applyColoring(graph, result);
    save();
    out_ << "\n  Colored " << graph.vertexCount() << " exams (" << graph.edgeCount() << " conflicts) using "
         << result.strategyName << ".\n\n";
    out_ << ReportBuilder::timetableGrid(university_, university_.timetable(), false) << "\n";
    out_ << ReportBuilder::statusReport(university_, university_.timetableStatus());
    out_ << "\n  >>> TOTAL TIME SLOTS REQUIRED: " << result.colorsUsed << "   (lower bound " << graph.lowerBound()
         << ", upper bound " << graph.upperBound() << ")\n";
    out_ << "  Saved to timetable.json.\n";
}

void ConsoleApp::stepByStepDemo() {
    printTitle("STEP-BY-STEP GREEDY COLORING");
    const ConflictGraph graph = university_.buildConflictGraph();
    if (graph.empty()) {
        out_ << "  There are no exams to schedule yet.\n";
        return;
    }
    const std::optional<StrategyId> strategy = askStrategy(StrategyId::LargestDegreeFirst);
    if (!strategy) {
        return;
    }
    ColoringOptions options = coloringOptions(university_.timetable().config());
    options.recordTrace = true;
    const ColoringResult result = Scheduler::run(*strategy, graph, options);
    out_ << "\n" << ReportBuilder::coloringTrace(graph, result);
    if (input_.confirm("\n  Use this result as the official timetable?")) {
        university_.applyColoring(graph, result);
        save();
        out_ << "  Timetable updated: " << result.colorsUsed << " slots.\n";
    }
}

void ConsoleApp::compareStrategies() {
    printTitle("ORDERING EXPERIMENTS - WHOLE UNIVERSITY");
    const ConflictGraph graph = university_.buildConflictGraph();
    if (graph.empty()) {
        out_ << "  There are no exams to schedule yet.\n";
        return;
    }
    const ColoringOptions options = coloringOptions(university_.timetable().config());
    const std::vector<StrategyComparison> rows = Scheduler::compareAll(graph, options);
    out_ << "  " << graph.vertexCount() << " exams, " << graph.edgeCount() << " conflicts.\n\n";
    out_ << ReportBuilder::comparisonTable(graph, rows);
    const int trials = 500;
    out_ << "\n  Same greedy rule, " << trials << " random exam orders:\n";
    out_ << ReportBuilder::histogram(Scheduler::randomOrderDistribution(graph, options, trials), trials);
    out_ << "  -> The algorithm is identical every time; only the order changes the number of slots.\n";
    const StrategyComparison& best = Scheduler::best(rows);
    if (input_.confirm("\n  Apply the best result (" + best.result.strategyName + ", " +
                       std::to_string(best.metrics.slots) + " slots) as the timetable?")) {
        university_.applyColoring(graph, best.result);
        save();
        out_ << "  Timetable updated.\n";
    }
}

void ConsoleApp::viewStudentTimetable() {
    if (const Student* s = pickStudent("  Student")) {
        out_ << "\n" << ReportBuilder::studentTimetable(university_, university_.timetable(), s->id());
    }
}

void ConsoleApp::moveExamToSlot() {
    Timetable& tt = university_.timetable();
    if (tt.empty()) {
        out_ << "  Generate the timetable first.\n";
        return;
    }
    const Exam* exam = pickExam("  Exam to move");
    if (exam == nullptr) {
        return;
    }
    const std::string id = exam->id();
    const int current = tt.slotOf(id);
    out_ << "  " << id << " is currently in "
         << (current < 0 ? std::string("no slot") : "S" + std::to_string(current + 1) + " (" + tt.config().slotInfo(current).label() + ")")
         << ".\n\n";
    const int lastOption = tt.highestSlot() + 1; // allow opening one new slot
    const auto bySlot = tt.examsBySlot();
    TablePrinter t({"Slot", "When", "Exams already there", "Can " + id + " go here?"});
    t.maxWidth(2, 30).maxWidth(3, 40);
    for (int s = 0; s <= lastOption; ++s) {
        const auto it = bySlot.find(s);
        const std::vector<std::string> blocking = university_.examsBlockingSlot(id, s);
        std::string verdict = blocking.empty() ? "yes" : "NO - shares students with " + text::join(blocking, ", ");
        if (s == current) {
            verdict = "(current slot)";
        }
        t.addRow({"S" + std::to_string(s + 1), tt.config().slotInfo(s).label(),
                  it == bySlot.end() ? "-" : text::join(it->second, ", "), verdict});
    }
    out_ << t.render();
    const std::optional<int> target =
        input_.readInt("  Move to slot number (Enter = cancel): ", 1, lastOption + 1, true);
    if (target) {
        report(university_.moveExam(id, *target - 1));
    }
}

void ConsoleApp::timetableSettings() {
    for (;;) {
        TimetableConfig& cfg = university_.timetable().config();
        std::vector<std::string> periods;
        for (const Period& p : cfg.periods()) {
            periods.push_back(p.label());
        }
        std::string status = "  First exam day   : " + cfg.startDate().prettyWithYear() +
                             "\n  Periods per day  : " + text::join(periods, ", ") +
                             "\n  No exams on      : " + cfg.excludedDaysLabel() +
                             "\n  Max exams / slot : " +
                             (cfg.maxExamsPerSlot() == 0 ? std::string("unlimited") : std::to_string(cfg.maxExamsPerSlot()));
        const int choice = showMenu("TIMETABLE SETTINGS",
                                    {"Change the first exam day", "Change the exam periods of a day",
                                     "Change the days without exams", "Change the max exams per slot (room limit)"},
                                    status);
        if (choice == 0) {
            return;
        }
        std::string error;
        bool changed = false;
        if (choice == 1) {
            if (const std::optional<Date> d = input_.readDate("  First exam day YYYY-MM-DD (Enter = cancel): ", true)) {
                cfg.setStartDate(*d);
                changed = true;
            }
        } else if (choice == 2) {
            const std::optional<int> count = input_.readInt("  How many periods per day? (1-6, Enter = cancel): ", 1, 6, true);
            if (count) {
                std::vector<Period> list;
                for (int i = 1; i <= *count; ++i) {
                    Period p;
                    p.startMinutes = input_.readClock("    Period " + std::to_string(i) + " start HH:MM: ", false).value();
                    p.endMinutes = input_.readClock("    Period " + std::to_string(i) + " end   HH:MM: ", false).value();
                    list.push_back(p);
                }
                changed = cfg.setPeriods(list, error);
            }
        } else if (choice == 3) {
            const std::string line =
                input_.readLine("  Days without exams, e.g. Sat,Sun  (none = every day, Enter = cancel): ");
            if (!line.empty()) {
                std::set<int> days;
                bool ok = true;
                if (text::toLower(line) != "none") {
                    for (const std::string& part : text::split(line, ',')) {
                        int wd = 0;
                        if (timeutil::tryParseWeekday(part, wd)) {
                            days.insert(wd);
                        } else {
                            ok = false;
                            error = "\"" + text::trim(part) + "\" is not a weekday";
                        }
                    }
                }
                changed = ok && cfg.setExcludedWeekdays(days, error);
            }
        } else if (choice == 4) {
            if (const std::optional<int> cap =
                    input_.readInt("  Max exams in one slot (0 = unlimited, Enter = cancel): ", 0, 100, true)) {
                cfg.setMaxExamsPerSlot(*cap);
                changed = true;
                out_ << "  Regenerate the timetable to apply the new limit.\n";
            }
        }
        if (changed) {
            save();
            out_ << "  Settings saved. Exams keep their slot numbers; only the dates/times shown change.\n";
        } else if (!error.empty()) {
            out_ << "  ! " << error << "\n";
        }
    }
}

void ConsoleApp::clearTimetable() {
    if (university_.timetable().empty()) {
        out_ << "  The timetable is already empty.\n";
        return;
    }
    if (input_.confirm("  Remove every exam from the timetable (settings are kept)?")) {
        university_.timetable().clearAssignments();
        save();
        out_ << "  Timetable cleared - timetable.json now has no slots.\n";
    }
}

// ===========================================================================
// The colored graph - shown as a table in the console and saved as a picture
// ===========================================================================
void ConsoleApp::deliverGraphPicture(const ConflictGraph& graph, const TimetableConfig& config,
                                     const GraphPictureSpec& spec, const std::string& fileName) {
    out_ << "\n" << GraphPicture::consoleTable(graph, config, spec.slotOf);
    const std::filesystem::path file = store_.directory() / fileName;
    std::string error;
    if (!GraphPicture::save(file, GraphPicture::html(graph, config, spec), error)) {
        out_ << "  ! Could not save the picture: " << error << "\n";
        return;
    }
    out_ << "\n  Picture of the colored graph saved to:\n    " << file.string() << "\n";
    if (input_.confirm("  Open the picture in your browser now?")) {
        GraphPicture::openInBrowser(file);
        out_ << "  Opened in your browser. (If nothing appears, double-click the file in File Explorer.)\n";
    }
}

void ConsoleApp::showColoredGraph() {
    printTitle("THE COLORED CONFLICT GRAPH - WHOLE UNIVERSITY");
    const ConflictGraph graph = university_.buildConflictGraph();
    if (graph.empty()) {
        out_ << "  There are no exams yet.\n";
        return;
    }
    const Timetable& tt = university_.timetable();
    if (tt.empty()) {
        out_ << "  No timetable yet - generate it first (option 1), then come back here.\n";
        return;
    }
    std::set<std::string> ourExams;
    for (const GroupExam& ge : GroupPlanner(university_).groupExams()) {
        ourExams.insert(ge.examId);
    }
    GraphPictureSpec spec;
    spec.title = "Whole university - colored conflict graph";
    spec.subtitle = "Strategy: " + (tt.strategy().empty() ? std::string("-") : tt.strategy()) +
                    (ourExams.empty() ? std::string() : ". Thick rings = our group's exams.");
    for (int v = 0; v < graph.vertexCount(); ++v) {
        spec.slotOf.push_back(tt.slotOf(graph.examId(v)));
        spec.highlight.push_back(ourExams.count(graph.examId(v)) > 0);
    }
    deliverGraphPicture(graph, tt.config(), spec, "colored_graph_university.html");
}
