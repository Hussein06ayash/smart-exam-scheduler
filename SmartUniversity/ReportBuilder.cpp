#include "ReportBuilder.h"

#include "DateTime.h"
#include "TablePrinter.h"
#include "TextUtils.h"
#include "University.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace {

std::string fixed1(double value) {
    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    oss.precision(1);
    oss << value;
    return oss.str();
}

std::string slotTag(int slot) {
    return "S" + std::to_string(slot + 1);
}

} // namespace

std::string ReportBuilder::names(const University& university, const std::vector<std::string>& studentIds,
                                 std::size_t maxShown) {
    std::vector<std::string> shown;
    for (std::size_t i = 0; i < studentIds.size() && i < maxShown; ++i) {
        const Student* s = university.students().find(studentIds[i]);
        shown.push_back(s == nullptr ? studentIds[i] : s->name());
    }
    std::string out = text::join(shown, ", ");
    if (studentIds.size() > maxShown) {
        out += " +" + std::to_string(studentIds.size() - maxShown) + " more";
    }
    return out;
}

// ===========================================================================
// Conflict reports
// ===========================================================================
std::string ReportBuilder::graphSummary(const University& university, const ConflictGraph& graph) {
    std::ostringstream out;
    out << "  Conflict graph: each exam is a vertex; an edge joins two exams that share a student.\n\n";
    TablePrinter t({"Measure", "Value"});
    t.maxWidth(1, 60);
    t.addRow({"Exams (vertices)", std::to_string(graph.vertexCount())});
    t.addRow({"Conflicts (edges)", std::to_string(graph.edgeCount())});
    t.addRow({"Density", fixed1(graph.density() * 100.0) + "% of all possible pairs"});
    int maxDegVertex = -1;
    for (int v = 0; v < graph.vertexCount(); ++v) {
        if (maxDegVertex == -1 || graph.degree(v) > graph.degree(maxDegVertex)) {
            maxDegVertex = v;
        }
    }
    if (maxDegVertex >= 0) {
        t.addRow({"Most conflicted exam",
                  graph.examId(maxDegVertex) + " (conflicts with " + std::to_string(graph.degree(maxDegVertex)) + ")"});
    }
    int isolated = 0;
    for (int v = 0; v < graph.vertexCount(); ++v) {
        isolated += graph.degree(v) == 0 ? 1 : 0;
    }
    t.addRow({"Exams with no conflicts", std::to_string(isolated)});
    const Student* busiest = university.students().find(graph.busiestStudent());
    t.addRow({"Busiest student", busiest == nullptr ? "-"
                                                    : busiest->name() + " (" + std::to_string(graph.largestStudentLoad()) +
                                                          " exams)"});
    const std::vector<int> clique = graph.greedyClique();
    t.addRow({"Largest clique found", std::to_string(clique.size()) + " exams that all conflict pairwise"});
    t.addSeparator();
    t.addRow({"LOWER bound on slots", std::to_string(graph.lowerBound()) + "  (no timetable can use fewer)"});
    t.addRow({"UPPER bound (max deg + 1)", std::to_string(graph.upperBound()) + "  (greedy never needs more)"});
    out << t.render();
    if (!clique.empty()) {
        std::vector<std::string> ids;
        for (int v : clique) {
            ids.push_back(graph.examId(v));
        }
        out << "\n  Clique: " << text::join(ids, ", ") << "\n";
    }
    return out.str();
}

std::string ReportBuilder::conflictList(const University& university, const ConflictGraph& graph,
                                        std::size_t maxNames) {
    std::vector<std::pair<int, int>> edges = graph.edges();
    std::stable_sort(edges.begin(), edges.end(), [&graph](const std::pair<int, int>& a, const std::pair<int, int>& b) {
        return graph.sharedStudents(a.first, a.second).size() > graph.sharedStudents(b.first, b.second).size();
    });
    if (edges.empty()) {
        return "  No conflicts - no two exams share a student.\n";
    }
    TablePrinter t({"#", "Exam A", "Exam B", "Shared", "Students in both"});
    t.align(0, TablePrinter::Align::Right).align(3, TablePrinter::Align::Right).maxWidth(4, 58);
    int n = 0;
    for (const auto& e : edges) {
        const std::vector<std::string>& shared = graph.sharedStudents(e.first, e.second);
        t.addRow({std::to_string(++n), graph.examId(e.first), graph.examId(e.second), std::to_string(shared.size()),
                  names(university, shared, maxNames)});
    }
    return t.render() + "  " + text::plural(edges.size(), "conflicting pair", "conflicting pairs") +
           " - these exams must NEVER share a time slot.\n";
}

std::string ReportBuilder::conflictMatrix(const ConflictGraph& graph) {
    const int n = graph.vertexCount();
    if (n == 0) {
        return "  (no exams)\n";
    }
    if (n > 40) {
        return "  Matrix skipped: " + std::to_string(n) + " exams is too wide for the console (use the list view).\n";
    }
    std::size_t nameWidth = 4;
    for (int v = 0; v < n; ++v) {
        nameWidth = std::max(nameWidth, graph.examId(v).size());
    }
    std::ostringstream out;
    out << "  Number = students shared by the two exams, '.' = no conflict\n\n";
    out << "  " << text::padRight("", nameWidth + 5);
    for (int c = 0; c < n; ++c) {
        out << text::padLeft(std::to_string(c + 1), 3);
    }
    out << "   deg\n";
    for (int r = 0; r < n; ++r) {
        out << "  " << text::padLeft(std::to_string(r + 1), 3) << "  " << text::padRight(graph.examId(r), nameWidth);
        for (int c = 0; c < n; ++c) {
            std::string cell = ".";
            if (r == c) {
                cell = "\\";
            } else if (graph.adjacent(r, c)) {
                cell = std::to_string(graph.sharedStudents(r, c).size());
            }
            out << text::padLeft(cell, 3);
        }
        out << text::padLeft(std::to_string(graph.degree(r)), 6) << "\n";
    }
    return out.str();
}

std::string ReportBuilder::examConflicts(const University& university, const ConflictGraph& graph,
                                         const std::string& examId) {
    const int v = graph.indexOf(examId);
    if (v < 0) {
        return "  Exam not found in the graph.\n";
    }
    std::ostringstream out;
    out << "  " << examId << "  " << graph.label(v) << "\n";
    out << "  Students: " << graph.enrollment(v) << "   Conflicts with " << graph.degree(v) << " other exam(s)\n\n";
    if (graph.degree(v) == 0) {
        out << "  This exam can go in ANY slot.\n";
        return out.str();
    }
    TablePrinter t({"Conflicting exam", "Course", "Shared", "Who"});
    t.align(2, TablePrinter::Align::Right).maxWidth(1, 34).maxWidth(3, 46);
    for (int u : graph.neighbours(v)) {
        const std::vector<std::string>& shared = graph.sharedStudents(v, u);
        t.addRow({graph.examId(u), graph.label(u), std::to_string(shared.size()), names(university, shared, 4)});
    }
    out << t.render();
    const int slot = university.timetable().slotOf(examId);
    if (slot >= 0) {
        out << "\n  Currently in " << slotTag(slot) << " (" << university.timetable().config().slotInfo(slot).label()
            << ")\n";
    }
    return out.str();
}

std::string ReportBuilder::studentLoads(const University& university, std::size_t top) {
    struct Load {
        const Student* student;
        std::size_t exams;
    };
    std::vector<Load> loads;
    for (const auto& entry : university.students()) {
        loads.push_back({&entry.second, university.examsOfStudent(entry.first).size()});
    }
    std::stable_sort(loads.begin(), loads.end(), [](const Load& a, const Load& b) { return a.exams > b.exams; });
    TablePrinter t({"Student", "Name", "Exams", "Exam IDs"});
    t.align(2, TablePrinter::Align::Right).maxWidth(3, 60);
    for (std::size_t i = 0; i < loads.size() && i < top; ++i) {
        std::vector<std::string> ids;
        for (const Exam* e : university.examsOfStudent(loads[i].student->id())) {
            ids.push_back(e->id());
        }
        t.addRow({loads[i].student->id(), loads[i].student->name(), std::to_string(loads[i].exams), text::join(ids, ", ")});
    }
    return t.render() + "  A student with k exams forces at least k different slots (their exams form a clique).\n";
}

// ===========================================================================
// Timetable views
// ===========================================================================
std::string ReportBuilder::timetableGrid(const University& university, const Timetable& timetable, bool showMembers) {
    if (timetable.empty()) {
        return "  The timetable is empty - generate it first.\n";
    }
    const TimetableConfig& cfg = timetable.config();
    const int perDay = std::max(1, cfg.periodsPerDay());
    const int lastDay = timetable.highestSlot() / perDay;
    const auto bySlot = timetable.examsBySlot();
    const std::set<std::string> members = university.groupMemberIds();

    std::vector<std::string> headers{"Exam day"};
    for (int p = 0; p < perDay; ++p) {
        headers.push_back("P" + std::to_string(p + 1) + "  " + cfg.periods()[static_cast<std::size_t>(p)].label());
    }
    TablePrinter t(headers);
    for (int p = 0; p < perDay; ++p) {
        t.maxWidth(static_cast<std::size_t>(p) + 1, 24);
    }
    for (int day = 0; day <= lastDay; ++day) {
        std::vector<std::string> row;
        const Date date = cfg.examDay(day);
        row.push_back("Day " + std::to_string(day + 1) + "\n" + date.pretty());
        for (int p = 0; p < perDay; ++p) {
            const int slot = day * perDay + p;
            const auto it = bySlot.find(slot);
            if (it == bySlot.end()) {
                row.emplace_back("-");
                continue;
            }
            std::vector<std::string> lines{slotTag(slot)};
            for (const std::string& examId : it->second) {
                std::string line = "  " + examId;
                if (showMembers) {
                    std::vector<std::string> who;
                    for (const std::string& sid : university.studentsOfExam(examId)) {
                        if (members.count(sid) > 0) {
                            const std::string full = university.students().find(sid)->name();
                            who.push_back(full.substr(0, full.find(' ')));
                        }
                    }
                    line += " " + text::join(who, "+");
                } else {
                    line += " (" + std::to_string(university.studentsOfExam(examId).size()) + ")";
                }
                lines.push_back(line);
            }
            row.push_back(text::join(lines, "\n"));
        }
        t.addRow(row);
        if (day < lastDay) {
            t.addSeparator();
        }
    }
    std::ostringstream out;
    out << t.render();
    out << "  " << (showMembers ? "Names = group members sitting the exam" : "(n) = students sitting the exam")
        << ".  Excluded weekdays: " << cfg.excludedDaysLabel() << "\n";
    return out.str();
}

std::string ReportBuilder::timetableList(const University& university, const Timetable& timetable) {
    if (timetable.empty()) {
        return "  The timetable is empty - generate it first.\n";
    }
    TablePrinter t({"Slot", "Date", "Time", "Exam", "Course", "Students"});
    t.align(5, TablePrinter::Align::Right).maxWidth(4, 36);
    int previous = -1;
    for (const auto& entry : timetable.examsBySlot()) {
        if (previous != -1) {
            t.addSeparator();
        }
        previous = entry.first;
        const SlotInfo info = timetable.config().slotInfo(entry.first);
        bool first = true;
        for (const std::string& examId : entry.second) {
            t.addRow({first ? slotTag(entry.first) : "", first ? info.date.pretty() : "",
                      first ? info.period.label() : "", examId, university.examLabel(examId),
                      std::to_string(university.studentsOfExam(examId).size())});
            first = false;
        }
    }
    return t.render();
}

std::string ReportBuilder::studentTimetable(const University& university, const Timetable& timetable,
                                            const std::string& studentId) {
    const Student* student = university.students().find(studentId);
    if (student == nullptr) {
        return "  Student not found.\n";
    }
    struct Row {
        int slot;
        const Exam* exam;
    };
    std::vector<Row> rows;
    for (const Exam* exam : university.examsOfStudent(studentId)) {
        rows.push_back({timetable.slotOf(exam->id()), exam});
    }
    std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
        if ((a.slot < 0) != (b.slot < 0)) {
            return b.slot < 0; // unscheduled last
        }
        return a.slot < b.slot;
    });
    std::ostringstream out;
    out << "  Exam timetable for " << student->name() << " (" << student->id() << ")\n\n";
    if (rows.empty()) {
        out << "  This student is not registered in any course with an exam.\n";
        return out.str();
    }
    TablePrinter t({"Slot", "Date", "Time", "Exam", "Course"});
    t.maxWidth(4, 40);
    std::map<int, int> perDay;
    for (const Row& r : rows) {
        if (r.slot < 0) {
            t.addRow({"-", "not scheduled", "", r.exam->id(), university.examLabel(r.exam->id())});
            continue;
        }
        const SlotInfo info = timetable.config().slotInfo(r.slot);
        ++perDay[info.dayIndex];
        t.addRow({slotTag(r.slot), info.date.pretty(), info.period.label(), r.exam->id(), university.examLabel(r.exam->id())});
    }
    out << t.render();
    for (const auto& d : perDay) {
        if (d.second > 1) {
            out << "  Note: " << d.second << " exams on " << timetable.config().examDay(d.first).pretty()
                << " (allowed - they are in different periods).\n";
        }
    }
    return out.str();
}

std::string ReportBuilder::statusReport(const University& university, const TimetableStatus& status) {
    std::ostringstream out;
    out << "  Scheduled exams   : " << status.scheduled << " / " << status.totalExams << "\n";
    out << "  TOTAL TIME SLOTS  : " << status.slotsUsed << "   (over " << status.daysUsed << " exam day(s))\n";
    out << "  Hard clashes      : " << status.clashes.size()
        << (status.clashes.empty() ? "   (no student has two exams at the same time)" : "   <-- PROBLEM") << "\n";
    out << "  Same-day pairs    : " << status.sameDayPairs
        << "   (a student with two exams on one day - allowed, but tiring)\n";
    const ConflictGraph graph = status.clashes.empty() ? ConflictGraph() : university.buildConflictGraph();
    for (const auto& clash : status.clashes) {
        const int a = graph.indexOf(clash.first);
        const int b = graph.indexOf(clash.second);
        out << "    CLASH: " << clash.first << " and " << clash.second << " are both in "
            << slotTag(university.timetable().slotOf(clash.first)) << "  -> shared: "
            << names(university, graph.sharedStudents(a, b), 5) << "\n";
    }
    if (!status.unscheduled.empty()) {
        out << "  Not scheduled yet : " << text::join(status.unscheduled, ", ") << "\n";
    }
    for (const std::string& id : status.tooLong) {
        out << "  Warning: " << id << " lasts longer than its period - consider longer periods in the settings.\n";
    }
    out << "  Verdict           : "
        << (status.isValid() ? "VALID - conflict-free timetable"
                             : "NEEDS ATTENTION - regenerate (Timetable > 1) or move exams (Timetable > 7)")
        << "\n";
    return out.str();
}

// ===========================================================================
// Algorithm views
// ===========================================================================
std::string ReportBuilder::coloringTrace(const ConflictGraph& graph, const ColoringResult& result) {
    const bool dsatur = result.strategy == StrategyId::DSatur;
    const int total = std::max(1, result.colorsUsed);

    // Column header "  S1  S2  S3 ..." - one 4-character cell per slot.
    std::string stripHeader;
    for (int s = 0; s < total; ++s) {
        stripHeader += text::padLeft(slotTag(s), 4);
    }
    std::vector<std::string> headers{"Step", "Exam", "Deg"};
    if (dsatur) {
        headers.emplace_back("Sat");
    }
    headers.push_back(stripHeader);
    headers.emplace_back("-> Slot");
    TablePrinter t(headers);
    const std::size_t stripCol = dsatur ? 4 : 3;
    t.align(0, TablePrinter::Align::Right).align(2, TablePrinter::Align::Right);
    t.maxWidth(stripCol, stripHeader.size() + 2);
    if (dsatur) {
        t.align(3, TablePrinter::Align::Right);
    }

    std::vector<std::string> story; // a few plain-English explanations for the demo
    bool toldFirst = false;
    bool toldNew = false;
    bool toldReuse = false;
    int open = 0; // slots that exist before this step
    int step = 0;
    for (const TraceStep& ts : result.trace) {
        ++step;
        std::map<int, std::vector<std::string>> blockers;
        for (const auto& b : ts.blocked) {
            blockers[b.first].push_back(graph.examId(b.second));
        }
        const std::set<int> full(ts.fullSlots.begin(), ts.fullSlots.end());
        std::string strip;
        for (int s = 0; s < total; ++s) {
            char mark = ' ';
            if (s == ts.chosenSlot) {
                mark = '#';
            } else if (s < open) {
                mark = blockers.count(s) > 0 ? 'x' : (full.count(s) > 0 ? 'F' : '.');
            }
            strip += text::padLeft(std::string(1, mark), 4);
        }
        std::vector<std::string> row{std::to_string(step), graph.examId(ts.vertex), std::to_string(ts.degree)};
        if (dsatur) {
            row.push_back(std::to_string(ts.saturation));
        }
        row.push_back(strip);
        row.push_back(slotTag(ts.chosenSlot) + (ts.openedNewSlot ? " new" : ""));
        t.addRow(row);

        const std::string who = "Step " + std::to_string(step) + ": " + graph.examId(ts.vertex);
        if (!toldFirst) {
            story.push_back(who + " goes first (" + std::to_string(ts.degree) +
                            " conflicts). Nothing is colored yet, so it takes " + slotTag(ts.chosenSlot) + ".");
            toldFirst = true;
        } else if (ts.openedNewSlot && open > 0 && !toldNew) {
            std::vector<std::string> because;
            for (const auto& entry : blockers) {
                because.push_back(slotTag(entry.first) + " has " + entry.second.front());
            }
            story.push_back(who + " conflicts with something in every existing slot (" + text::join(because, ", ") +
                            "), so a NEW slot " + slotTag(ts.chosenSlot) + " is opened.");
            toldNew = true;
        } else if (!ts.openedNewSlot && !blockers.empty() && !toldReuse) {
            std::vector<std::string> because;
            for (const auto& entry : blockers) {
                because.push_back(slotTag(entry.first) + " (" + entry.second.front() + ")");
            }
            story.push_back(who + " is blocked from " + text::join(because, ", ") +
                            " but shares no student with anything in " + slotTag(ts.chosenSlot) +
                            ", so it REUSES that slot.");
            toldReuse = true;
        }
        open = std::max(open, ts.chosenSlot + 1);
    }

    std::ostringstream out;
    out << "  Strategy: " << result.strategyName << "\n";
    out << "  Greedy rule: put each exam in the SMALLEST slot that none of its conflicting exams use.\n";
    out << "  x = slot already used by a conflicting exam   . = free   # = chosen";
    if (dsatur) {
        out << "\n  Sat = number of different slots its neighbours already use (DSatur always picks the highest)";
    }
    out << "\n\n" << t.render();
    out << "  Result: " << result.colorsUsed << " time slots.\n\n";
    for (const std::string& line : story) {
        out << "  * " << line << "\n";
    }
    return out.str();
}

std::string ReportBuilder::comparisonTable(const ConflictGraph& graph, const std::vector<StrategyComparison>& rows) {
    if (rows.empty()) {
        return "";
    }
    const StrategyComparison& winner = Scheduler::best(rows);
    TablePrinter t({"Ordering strategy", "Slots", "Days", "Same-day pairs", "Coloring order (first exams)"});
    t.align(1, TablePrinter::Align::Right)
        .align(2, TablePrinter::Align::Right)
        .align(3, TablePrinter::Align::Right)
        .maxWidth(0, 44)
        .maxWidth(4, 44);
    for (const StrategyComparison& row : rows) {
        std::vector<std::string> first;
        for (std::size_t i = 0; i < row.result.visitOrder.size() && i < 4; ++i) {
            first.push_back(graph.examId(row.result.visitOrder[i]));
        }
        const bool isBest = &row == &winner;
        t.addRow({(isBest ? "* " : "  ") + row.result.strategyName, std::to_string(row.metrics.slots),
                  std::to_string(row.metrics.days), std::to_string(row.metrics.sameDayPairs), text::join(first, ", ") + "..."});
    }
    std::ostringstream out;
    out << t.render();
    out << "  * = best (fewest slots, then fewest same-day pairs).  Lower bound = " << graph.lowerBound()
        << ", upper bound = " << graph.upperBound() << ".\n";
    if (winner.metrics.slots == graph.lowerBound()) {
        out << "  The best result EQUALS the lower bound, so it is provably optimal for this data.\n";
    }
    return out.str();
}

std::string ReportBuilder::histogram(const std::map<int, int>& slotsToCount, int trials) {
    std::ostringstream out;
    int most = 1;
    for (const auto& entry : slotsToCount) {
        most = std::max(most, entry.second);
    }
    for (const auto& entry : slotsToCount) {
        const double pct = trials > 0 ? 100.0 * entry.second / trials : 0.0;
        const auto bar = static_cast<std::size_t>(std::lround(40.0 * entry.second / most));
        out << "  " << text::padLeft(std::to_string(entry.first), 3) << " slots |" << text::padRight(text::repeat('#', bar), 40)
            << "| " << text::padLeft(fixed1(pct), 5) << "%  (" << entry.second << " orders)\n";
    }
    return out.str();
}

std::string ReportBuilder::fullConflictReport(const University& university) {
    const ConflictGraph graph = university.buildConflictGraph();
    std::ostringstream out;
    const std::string rule = text::repeat('=', 78);
    out << rule << "\n  SMART UNIVERSITY - EXAM CONFLICT REPORT\n  Generated " << timeutil::utcTimestampNow() << "\n"
        << rule << "\n\n";
    out << "  Students: " << university.students().size() << "   Courses: " << university.courses().size()
        << "   Registrations: " << university.registrations().size() << "   Exams: " << university.exams().size()
        << "\n\n";
    out << "1. GRAPH SUMMARY\n" << graphSummary(university, graph) << "\n";
    out << "2. ALL CONFLICTING EXAM PAIRS\n" << conflictList(university, graph, 50) << "\n";
    out << "3. CONFLICT MATRIX\n" << conflictMatrix(graph) << "\n";
    out << "4. STUDENT EXAM LOADS (top 10)\n" << studentLoads(university, 10) << "\n";
    out << "5. CURRENT TIMETABLE CHECK\n" << statusReport(university, university.timetableStatus()) << "\n";
    out << "6. CURRENT TIMETABLE\n" << timetableList(university, university.timetable()) << "\n";
    return out.str();
}
