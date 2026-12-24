// ConsoleApp - the PERSONAL COMPONENT: real exam scheduling for our 3-person group.
#include "ConsoleApp.h"

#include "GroupPlanner.h"
#include "ReportBuilder.h"
#include "Scheduler.h"
#include "TablePrinter.h"
#include "TextUtils.h"

#include <algorithm>
#include <map>
#include <ostream>
#include <set>

namespace {

std::string firstName(const std::string& fullName) {
    return fullName.substr(0, fullName.find(' '));
}

std::string memberNames(const University& university, const std::vector<std::string>& ids) {
    if (ids.size() == University::kGroupSize && university.groupMembers().size() == University::kGroupSize) {
        return "all three of us";
    }
    std::vector<std::string> names;
    for (const std::string& id : ids) {
        const Student* s = university.students().find(id);
        names.push_back(s == nullptr ? id : firstName(s->name()));
    }
    return text::join(names, " + ");
}

} // namespace

void ConsoleApp::groupMenu() {
    for (;;) {
        const GroupPlanner planner(university_);
        std::string status;
        if (!planner.hasMembers()) {
            status = "  No group members chosen yet - start with option 2.";
        } else {
            std::vector<std::string> names;
            for (const Student* s : planner.members()) {
                names.push_back(s->name());
            }
            status = "  Members : " + text::join(names, ", ") + "\n  Exams   : " +
                     std::to_string(planner.groupExams().size()) + " in total, " +
                     std::to_string(planner.sharedExams().size()) + " shared by two or more of us" +
                     "\n  Our plan: " +
                     (university_.groupTimetable().empty()
                          ? std::string("not generated yet (option 5)")
                          : std::to_string(university_.groupTimetable().slotsUsed()) + " time slots");
        }
        const int choice = showMenu("OUR GROUP - PERSONAL EXAM PLAN",
                                    {"Show our members and their real exams", "Choose the 3 group members",
                                     "Enter a member's real course + official exam date",
                                     "Shared exams and conflicts between us", "Generate our personalized timetable",
                                     "Compare with the university's official schedule",
                                     "Ordering experiments (every strategy + random orders)",
                                     "Try our own exam order (type it in)", "Show our colored graph (picture)"},
                                    status);
        switch (choice) {
        case 0: return;
        case 1: showGroup(); break;
        case 2: chooseGroupMembers(); break;
        case 3: enterRealExam(); break;
        case 4: showSharedExams(); break;
        case 5: generateGroupTimetable(); break;
        case 6: compareWithOfficial(); break;
        case 7: orderingExperiments(); break;
        case 8: tryOwnOrder(); break;
        case 9: showGroupGraph(); break;
        default: break;
        }
        input_.pause();
    }
}

const Student* ConsoleApp::pickGroupMember() {
    const std::vector<const Student*> members = university_.groupMembers();
    if (members.empty()) {
        out_ << "  Choose the group members first (option 2).\n";
        return nullptr;
    }
    for (std::size_t i = 0; i < members.size(); ++i) {
        out_ << "    " << (i + 1) << "  " << members[i]->name() << " (" << members[i]->id() << ")\n";
    }
    const std::optional<int> n =
        input_.readInt("  Which member? (Enter = cancel): ", 1, static_cast<int>(members.size()), true);
    return n ? members[static_cast<std::size_t>(*n - 1)] : nullptr;
}

void ConsoleApp::showGroup() {
    const GroupPlanner planner(university_);
    const std::vector<const Student*> members = planner.members();
    if (members.empty()) {
        out_ << "\n  No group members yet - use option 2.\n";
        return;
    }
    std::vector<std::string> headers{"Exam", "Course"};
    for (const Student* m : members) {
        headers.push_back(firstName(m->name()));
    }
    headers.emplace_back("Official date & time");
    TablePrinter t(headers);
    t.maxWidth(1, 32);
    std::vector<int> perMember(members.size(), 0);
    for (const GroupExam& ge : planner.groupExams()) {
        std::vector<std::string> row{ge.examId, ge.label};
        for (std::size_t i = 0; i < members.size(); ++i) {
            const bool takes = std::find(ge.memberIds.begin(), ge.memberIds.end(), members[i]->id()) != ge.memberIds.end();
            row.emplace_back(takes ? "  X" : "");
            perMember[i] += takes ? 1 : 0;
        }
        row.push_back(ge.hasOfficial ? ge.official.label() : "(not entered)");
        t.addRow(row);
    }
    t.addSeparator();
    std::vector<std::string> totals{"TOTAL", ""};
    for (int count : perMember) {
        totals.push_back(std::to_string(count));
    }
    totals.emplace_back("");
    t.addRow(totals);
    out_ << "\n" << t.render();
    out_ << "  X = this member sits the exam. Rows with two or more X are exams we share.\n";
}

void ConsoleApp::chooseGroupMembers() {
    const std::vector<const Student*> current = university_.groupMembers();
    out_ << "\n  Current members: ";
    for (const Student* s : current) {
        out_ << s->name() << " (" << s->id() << ")  ";
    }
    out_ << (current.empty() ? "none" : "") << "\n";
    if (!current.empty() && !input_.confirm("  Replace the group members?")) {
        return;
    }
    std::vector<std::string> ids;
    for (std::size_t i = 1; i <= University::kGroupSize; ++i) {
        const std::string label = "  Member " + std::to_string(i);
        if (input_.confirm(label + ": is this person already in the student list?")) {
            if (const Student* s = pickStudent(label)) {
                ids.push_back(s->id());
            }
        } else if (const std::optional<std::string> id = addStudent()) {
            ids.push_back(*id);
        }
    }
    if (ids.empty()) {
        out_ << "  No members chosen - nothing changed.\n";
        return;
    }
    report(university_.setGroupMembers(ids));
    if (ids.size() < University::kGroupSize) {
        out_ << "  Note: the project asks for 3 members; you can come back and add the rest.\n";
    }
}

void ConsoleApp::enterRealExam() {
    printTitle("ENTER A REAL COURSE AND ITS OFFICIAL EXAM");
    const Student* member = pickGroupMember();
    if (member == nullptr) {
        return;
    }
    const std::string sid = member->id();
    const std::string name = member->name();
    for (;;) {
        const std::optional<std::string> entered = input_.readText(
            "\n  Course code as on your transcript, e.g. CSC310 (Enter = done): ",
            [](const std::string& v) { return text::isValidId(text::normalizeId(v), 3, 12); },
            "Use 3-12 letters/digits.", true);
        if (!entered) {
            break;
        }
        const std::string code = text::normalizeId(*entered);
        if (university_.courses().contains(code)) {
            out_ << "  Found " << university_.courses().find(code)->label() << "\n";
        } else {
            out_ << "  " << code << " is new - a few details:\n";
            if (!addCourse(code)) {
                continue;
            }
        }
        if (!university_.registrations().contains(sid, code)) {
            report(university_.registerStudent(sid, code));
        }
        std::vector<const Exam*> exams = university_.examsOfCourse(code);
        std::string examId;
        if (exams.empty()) {
            const std::optional<int> minutes =
                input_.readInt("  Exam duration in minutes (Enter = 120): ", Exam::kMinDuration, Exam::kMaxDuration, true);
            examId = university_.suggestExamId(code, ExamType::Final);
            report(university_.addExam(Exam(examId, code, ExamType::Final, minutes.value_or(120))));
        } else if (exams.size() == 1) {
            examId = exams.front()->id();
        } else {
            for (std::size_t i = 0; i < exams.size(); ++i) {
                out_ << "    " << (i + 1) << "  " << exams[i]->summary() << "\n";
            }
            const int n = input_.readInt("  Which exam? ", 1, static_cast<int>(exams.size()), false).value();
            examId = exams[static_cast<std::size_t>(n - 1)]->id();
        }
        const Exam* exam = university_.exams().find(examId);
        if (exam == nullptr) {
            continue;
        }
        if (exam->hasOfficialSlot()) {
            out_ << "  Official slot on record: " << exam->officialSlot().label()
                 << " (Enter at the date prompt keeps it)\n";
        }
        if (const std::optional<OfficialSlot> official = askOfficialSlot(examId)) {
            Exam updated = *exam;
            updated.setOfficialSlot(*official);
            report(university_.updateExam(updated));
        }
        if (!input_.confirm("  Add another exam for " + name + "?")) {
            break;
        }
    }
    university_.groupTimetable().clearAssignments(); // our plan must be regenerated with the new data
    save();
}

void ConsoleApp::showSharedExams() {
    const GroupPlanner planner(university_);
    if (!planner.hasMembers()) {
        out_ << "\n  No group members yet - use option 2.\n";
        return;
    }
    printTitle("SHARED EXAMS AND CONFLICTS BETWEEN US");
    const std::vector<GroupExam> shared = planner.sharedExams();
    if (shared.empty()) {
        out_ << "  We do not share any exam.\n";
    } else {
        TablePrinter t({"Shared exam", "Course", "Taken by"});
        for (const GroupExam& ge : shared) {
            t.addRow({ge.examId, ge.label, memberNames(university_, ge.memberIds)});
        }
        out_ << "  Exams two or more of us sit together:\n" << t.render();
    }

    const ConflictGraph graph = planner.graph();
    out_ << "\n  Exam pairs that must NOT be at the same time (because one of us sits both):\n";
    TablePrinter c({"Exam A", "Exam B", "Because of"});
    for (const auto& e : graph.edges()) {
        c.addRow({graph.examId(e.first), graph.examId(e.second),
                  memberNames(university_, graph.sharedStudents(e.first, e.second))});
    }
    out_ << c.render() << "  " << graph.edgeCount() << " conflicts among " << graph.vertexCount()
         << " exams. Shared exams link our timetables together.\n";

    const std::vector<OfficialClash> clashes = planner.officialClashes();
    out_ << "\n  Official university schedule check: ";
    if (clashes.empty()) {
        out_ << "no member has two exams at the same time.\n";
    } else {
        out_ << clashes.size() << " CLASH(ES)!\n";
        for (const OfficialClash& oc : clashes) {
            out_ << "    " << university_.students().find(oc.memberId)->name() << ": " << oc.examA << " and " << oc.examB
                 << " overlap\n";
        }
    }
}

void ConsoleApp::generateGroupTimetable() {
    printTitle("OUR PERSONALIZED TIMETABLE");
    const GroupPlanner planner(university_);
    const ConflictGraph graph = planner.graph();
    if (graph.empty()) {
        out_ << "  No group exams yet - choose members (2) and enter exams (3).\n";
        return;
    }
    const std::optional<StrategyId> strategy = askStrategy(StrategyId::DSatur);
    if (!strategy) {
        return;
    }
    TimetableConfig config = planner.suggestedConfig();
    const int available = config.periodsPerDay();
    out_ << "\n  Fewer periods per day = fewer exams per day for each of us, but more exam days.\n";
    const std::optional<int> perDay = input_.readInt("  Exam periods per day in OUR plan (1-" + std::to_string(available) +
                                                         ", Enter = " + std::to_string(available) + "): ",
                                                     1, available, true);
    if (perDay && *perDay < available) {
        std::vector<Period> kept(config.periods().begin(), config.periods().begin() + *perDay);
        std::string error;
        config.setPeriods(kept, error);
    }
    const ColoringResult result = Scheduler::run(*strategy, graph, coloringOptions(config));
    planner.buildPlan(university_.groupTimetable(), graph, result, config);
    save();
    out_ << "\n  Graph built ONLY from our registrations: " << graph.vertexCount() << " exams, " << graph.edgeCount()
         << " conflicts.\n  Starting on " << config.startDate().prettyWithYear()
         << " (the university's first exam day for us).\n\n";
    out_ << ReportBuilder::timetableGrid(university_, university_.groupTimetable(), true);
    std::vector<std::string> busiest;
    for (const Student* m : planner.members()) {
        if (static_cast<int>(university_.examsOfStudent(m->id()).size()) == graph.largestStudentLoad()) {
            busiest.push_back(firstName(m->name()));
        }
    }
    out_ << "\n  >>> OUR GROUP NEEDS " << result.colorsUsed << " TIME SLOTS.  Lower bound = " << graph.lowerBound();
    if (busiest.size() == 1) {
        out_ << " (" << busiest.front() << " alone has " << graph.largestStudentLoad() << " exams)";
    } else if (!busiest.empty()) {
        out_ << " (" << text::join(busiest, ", ") << " each have " << graph.largestStudentLoad() << " exams)";
    }
    out_ << "\n";
    if (result.colorsUsed == graph.lowerBound()) {
        out_ << "  That is the minimum possible - this plan is optimal.\n";
    }
    for (const Student* m : planner.members()) {
        out_ << "\n" << ReportBuilder::studentTimetable(university_, university_.groupTimetable(), m->id());
    }
    out_ << "  Saved to group_timetable.json.\n";
}

void ConsoleApp::compareWithOfficial() {
    const GroupPlanner planner(university_);
    if (!planner.hasMembers()) {
        out_ << "\n  No group members yet - use option 2.\n";
        return;
    }
    if (university_.groupTimetable().empty()) {
        out_ << "\n  Our timetable has not been generated yet - generating it now with DSatur...\n";
        const ConflictGraph graph = planner.graph();
        if (graph.empty()) {
            out_ << "  No group exams yet.\n";
            return;
        }
        const TimetableConfig config = planner.suggestedConfig();
        planner.buildPlan(university_.groupTimetable(), graph,
                          Scheduler::run(StrategyId::DSatur, graph, coloringOptions(config)), config);
        save();
    }
    printTitle("OUR TIMETABLE vs THE UNIVERSITY'S OFFICIAL SCHEDULE");
    const PlanComparison cmp = planner.compare(university_.groupTimetable());

    TablePrinter rows({"Course", "Who", "Official (university)", "Ours (generated)"});
    rows.maxWidth(0, 32).maxWidth(1, 20);
    std::vector<PlanRow> sorted = cmp.rows;
    std::stable_sort(sorted.begin(), sorted.end(), [](const PlanRow& a, const PlanRow& b) {
        if (a.exam.hasOfficial != b.exam.hasOfficial) {
            return a.exam.hasOfficial;
        }
        if (a.exam.official.date != b.exam.official.date) {
            return a.exam.official.date < b.exam.official.date;
        }
        return a.exam.official.startMinutes < b.exam.official.startMinutes;
    });
    for (const PlanRow& r : sorted) {
        rows.addRow({r.exam.label, memberNames(university_, r.exam.memberIds),
                     r.exam.hasOfficial ? r.exam.official.label() : "(not entered)",
                     r.ourSlot < 0 ? "-" : "S" + std::to_string(r.ourSlot + 1) + " " + r.ourInfo.label()});
    }
    out_ << rows.render() << "\n";

    TablePrinter summary({"Measure", "Official", "Ours"});
    summary.align(1, TablePrinter::Align::Right).align(2, TablePrinter::Align::Right);
    summary.addRow({"Exams with a date", std::to_string(cmp.official.exams), std::to_string(cmp.ours.exams)});
    summary.addRow({"Different sittings (time slots)", std::to_string(cmp.official.slots), std::to_string(cmp.ours.slots)});
    summary.addRow({"Exam days", std::to_string(cmp.official.days), std::to_string(cmp.ours.days)});
    summary.addRow({"Calendar span (first to last exam)", std::to_string(cmp.official.spanDays) + " days",
                    std::to_string(cmp.ours.spanDays) + " days"});
    summary.addRow({"Two exams on one day (member-pairs)", std::to_string(cmp.official.sameDayPairs),
                    std::to_string(cmp.ours.sameDayPairs)});
    summary.addRow({"Most exams one of us has in a day", std::to_string(cmp.official.maxPerDay),
                    std::to_string(cmp.ours.maxPerDay)});
    summary.addRow({"Clashes (same time)", std::to_string(cmp.official.clashes), std::to_string(cmp.ours.clashes)});
    out_ << summary.render();

    out_ << "\n  What this tells us:\n";
    if (cmp.official.clashes == 0 && cmp.ours.clashes == 0) {
        out_ << "   - Both schedules are clash-free for the three of us.\n";
    } else if (cmp.official.clashes > 0) {
        out_ << "   - The official schedule has " << cmp.official.clashes
             << " clash(es) for us - ours has none (see option 4 for who).\n";
    }
    if (cmp.ours.slots > 0 && cmp.official.slots > 0) {
        if (cmp.ours.slots < cmp.official.slots) {
            out_ << "   - We need only " << cmp.ours.slots << " time slots; the university uses " << cmp.official.slots
                 << " different sittings for the same exams.\n";
        } else {
            out_ << "   - Both use " << cmp.ours.slots << " sittings, but ours fit into " << cmp.ours.days
                 << " day(s) instead of " << cmp.official.days << ".\n";
        }
        out_ << "     The university's timetable must fit EVERY student; ours only fits the three of us.\n";
    }
    if (cmp.ours.sameDayPairs > cmp.official.sameDayPairs) {
        out_ << "   - The price of being compact: more days with two exams (" << cmp.ours.sameDayPairs << " vs "
             << cmp.official.sameDayPairs << "). Fewer slots is not automatically kinder to students.\n";
    } else {
        out_ << "   - Our plan does not add any extra same-day exams compared with the official one.\n";
    }
    if (cmp.missingOfficial > 0) {
        out_ << "   - " << cmp.missingOfficial << " exam(s) have no official date yet - add them with option 3.\n";
    }
}

void ConsoleApp::orderingExperiments() {
    printTitle("ORDERING EXPERIMENTS");
    const GroupPlanner planner(university_);
    const ConflictGraph groupGraph = planner.graph();
    const ConflictGraph fullGraph = university_.buildConflictGraph();
    const ColoringOptions options = coloringOptions(university_.timetable().config());

    // Runs one experiment and returns the share of random orders that reached the lower bound.
    auto experiment = [&](const std::string& title, const ConflictGraph& graph, int trials) {
        out_ << "  " << title << " - " << graph.vertexCount() << " exams, " << graph.edgeCount() << " conflicts\n\n";
        const std::vector<StrategyComparison> rows = Scheduler::compareAll(graph, options);
        out_ << ReportBuilder::comparisonTable(graph, rows);
        const std::map<int, int> histogram = Scheduler::randomOrderDistribution(graph, options, trials);
        out_ << "\n  " << trials << " random orders:\n" << ReportBuilder::histogram(histogram, trials) << "\n";
        int worst = 0;
        for (const StrategyComparison& r : rows) {
            worst = std::max(worst, r.metrics.slots);
        }
        const auto atBound = histogram.find(graph.lowerBound());
        const int hits = atBound == histogram.end() ? 0 : atBound->second;
        out_ << "  -> Only " << (100 * hits / trials) << "% of random orders reach the minimum of " << graph.lowerBound()
             << " slots; the worst named strategy needs " << worst << ".\n\n";
    };
    if (!groupGraph.empty()) {
        experiment("A) OUR GROUP ONLY", groupGraph, 200);
    }
    if (!fullGraph.empty()) {
        experiment("B) WHOLE UNIVERSITY", fullGraph, 500);
    }
    out_ << "  Takeaway: the greedy rule never changes - only the ORDER does. Putting the most constrained\n"
            "  exams first (Welsh-Powell, DSatur, smallest-last) reaches the minimum where random or naive\n"
            "  orders usually waste slots.\n";
}

void ConsoleApp::tryOwnOrder() {
    printTitle("TRY OUR OWN EXAM ORDER");
    out_ << "    1  Our group's exams\n    2  The whole university\n";
    const std::optional<int> scope = input_.readInt("  Which graph? (Enter = 1): ", 1, 2, true);
    const GroupPlanner planner(university_);
    const ConflictGraph graph = scope.value_or(1) == 2 ? university_.buildConflictGraph() : planner.graph();
    if (graph.empty()) {
        out_ << "  That graph has no exams.\n";
        return;
    }
    for (int v = 0; v < graph.vertexCount(); ++v) {
        out_ << "    " << text::padLeft(std::to_string(v + 1), 2) << "  " << text::padRight(graph.examId(v), 14)
             << " degree " << graph.degree(v) << "   " << graph.label(v) << "\n";
    }
    const std::string line =
        input_.readLine("\n  Type the order as numbers separated by spaces, e.g. 3 1 2 (Enter = cancel): ");
    if (line.empty()) {
        return;
    }
    std::vector<int> order;
    std::set<int> used;
    for (std::string token : text::split(line, ' ')) {
        token = text::trim(token);
        if (!token.empty() && token.back() == ',') {
            token.pop_back();
        }
        if (token.empty()) {
            continue;
        }
        int n = 0;
        if (!text::tryParseInt(token, n) || n < 1 || n > graph.vertexCount() || used.count(n - 1) > 0) {
            out_ << "  ! \"" << token << "\" is not a valid, unused exam number - ignored.\n";
            continue;
        }
        used.insert(n - 1);
        order.push_back(n - 1);
    }
    std::vector<std::string> appended;
    for (int v = 0; v < graph.vertexCount(); ++v) {
        if (used.count(v) == 0) {
            order.push_back(v);
            appended.push_back(graph.examId(v));
        }
    }
    if (!appended.empty()) {
        out_ << "  Not listed, added at the end in ID order: " << text::join(appended, ", ") << "\n";
    }
    ColoringOptions options = coloringOptions(university_.timetable().config());
    options.recordTrace = true;
    ColoringResult mine = ColoringStrategy::greedyInOrder(graph, order, options);
    mine.strategyName = "Your order";
    out_ << "\n" << ReportBuilder::coloringTrace(graph, mine);
    const std::vector<StrategyComparison> builtIn = Scheduler::compareAll(graph, options);
    const StrategyComparison& best = Scheduler::best(builtIn);
    out_ << "\n  Your order: " << mine.colorsUsed << " slots.  Best built-in strategy: " << best.metrics.slots
         << " slots (" << best.result.strategyName << ").  Lower bound: " << graph.lowerBound() << ".\n";
}

void ConsoleApp::showGroupGraph() {
    printTitle("OUR COLORED CONFLICT GRAPH");
    const GroupPlanner planner(university_);
    const ConflictGraph graph = planner.graph();
    if (graph.empty()) {
        out_ << "  No group exams yet - choose members (2) and enter exams (3).\n";
        return;
    }
    const Timetable& plan = university_.groupTimetable();
    if (plan.empty()) {
        out_ << "  Our plan is not generated yet - use option 5 first, then come back here.\n";
        return;
    }
    // Short names for the labels on the lines: first letters, or first names if two letters are equal.
    std::map<std::string, std::string> shortName;
    std::set<char> letters;
    bool lettersUnique = true;
    for (const Student* m : planner.members()) {
        const char letter = m->name().empty() ? '?' : m->name()[0];
        lettersUnique = lettersUnique && letters.insert(letter).second;
    }
    std::vector<std::string> legend;
    for (const Student* m : planner.members()) {
        const std::string first = firstName(m->name());
        shortName[m->id()] = lettersUnique ? first.substr(0, 1) : first;
        if (lettersUnique) {
            legend.push_back(first.substr(0, 1) + " = " + first);
        }
    }
    std::map<std::string, std::string> whoSits;
    for (const GroupExam& ge : planner.groupExams()) {
        std::vector<std::string> names;
        for (const std::string& id : ge.memberIds) {
            const Student* s = university_.students().find(id);
            names.push_back(s == nullptr ? id : firstName(s->name()));
        }
        whoSits[ge.examId] = text::join(names, ", ");
    }

    GraphPictureSpec spec;
    spec.title = "Our group - colored conflict graph";
    spec.subtitle = "Lines are labelled with who sits both exams" +
                    (legend.empty() ? std::string(".") : " (" + text::join(legend, ", ") + ").") +
                    " Strategy: " + (plan.strategy().empty() ? std::string("-") : plan.strategy()) + ".";
    for (int v = 0; v < graph.vertexCount(); ++v) {
        spec.slotOf.push_back(plan.slotOf(graph.examId(v)));
        spec.nodeNotes.push_back(whoSits[graph.examId(v)]);
    }
    for (const auto& e : graph.edges()) {
        const std::vector<std::string>& ids = graph.sharedStudents(e.first, e.second);
        if (ids.size() == University::kGroupSize && planner.members().size() == University::kGroupSize) {
            spec.edgeLabels.emplace_back("all 3");
            continue;
        }
        std::vector<std::string> names;
        for (const std::string& id : ids) {
            names.push_back(shortName.count(id) > 0 ? shortName[id] : id);
        }
        spec.edgeLabels.push_back(text::join(names, "+"));
    }
    deliverGraphPicture(graph, plan.config(), spec, "colored_graph_group.html");
    if (GraphPicture::clashCount(graph, spec.slotOf) > 0 ||
        std::any_of(spec.slotOf.begin(), spec.slotOf.end(), [](int s) { return s < 0; })) {
        out_ << "  Our plan is out of date (the registrations changed) - regenerate it with option 5.\n";
    }
}
