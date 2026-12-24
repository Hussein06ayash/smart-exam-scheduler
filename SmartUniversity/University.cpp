#include "University.h"

#include "DateTime.h"
#include "Scheduler.h"
#include "TextUtils.h"

#include <algorithm>
#include <map>

// ===========================================================================
// Students
// ===========================================================================
OpResult University::addStudent(const Student& student) {
    if (!students_.add(student)) {
        return OpResult::failure("A student with ID " + student.id() + " already exists.");
    }
    return OpResult::success("Student " + student.id() + " (" + student.name() + ") added.");
}

OpResult University::updateStudent(const Student& student) {
    if (!students_.update(student)) {
        return OpResult::failure("No student with ID " + student.id() + ".");
    }
    return OpResult::success("Student " + student.id() + " updated.");
}

OpResult University::removeStudent(const std::string& studentId) {
    const std::string id = text::normalizeId(studentId);
    const Student* s = students_.find(id);
    if (s == nullptr) {
        return OpResult::failure("No student with ID " + id + ".");
    }
    const std::string name = s->name();
    const std::size_t dropped = registrations_.removeStudent(id);
    students_.remove(id);
    return OpResult::success("Student " + id + " (" + name + ") deleted together with " +
                             text::plural(dropped, "registration", "registrations") + ".");
}

std::string University::suggestStudentId() const {
    int highest = 1000;
    for (const std::string& key : students_.keys()) {
        int number = 0;
        if (key.size() > 1 && key[0] == 'S' && text::tryParseInt(key.substr(1), number)) {
            highest = std::max(highest, number);
        }
    }
    return "S" + std::to_string(highest + 1);
}

// ===========================================================================
// Courses
// ===========================================================================
OpResult University::addCourse(const Course& course) {
    if (!courses_.add(course)) {
        return OpResult::failure("Course " + course.code() + " already exists.");
    }
    return OpResult::success("Course " + course.label() + " added.");
}

OpResult University::updateCourse(const Course& course) {
    if (!courses_.update(course)) {
        return OpResult::failure("No course with code " + course.code() + ".");
    }
    return OpResult::success("Course " + course.code() + " updated.");
}

OpResult University::removeCourse(const std::string& courseCode) {
    const std::string code = text::normalizeId(courseCode);
    if (!courses_.contains(code)) {
        return OpResult::failure("No course with code " + code + ".");
    }
    std::size_t examCount = 0;
    for (const Exam* exam : examsOfCourse(code)) {
        const std::string examId = exam->id(); // copy: the exam is about to be erased
        forgetExamInTimetables(examId);
        exams_.remove(examId);
        ++examCount;
    }
    const std::size_t dropped = registrations_.removeCourse(code);
    courses_.remove(code);
    return OpResult::success("Course " + code + " deleted with " + text::plural(examCount, "exam", "exams") +
                             " and " + text::plural(dropped, "registration", "registrations") + ".");
}

// ===========================================================================
// Registrations
// ===========================================================================
OpResult University::registerStudent(const std::string& studentId, const std::string& courseCode) {
    const std::string sid = text::normalizeId(studentId);
    const std::string code = text::normalizeId(courseCode);
    if (!students_.contains(sid)) {
        return OpResult::failure("No student with ID " + sid + ".");
    }
    if (!courses_.contains(code)) {
        return OpResult::failure("No course with code " + code + ".");
    }
    if (!registrations_.add(sid, code)) {
        return OpResult::failure(sid + " is already registered in " + code + ".");
    }
    return OpResult::success(students_.find(sid)->name() + " registered in " + courses_.find(code)->label() + ".");
}

OpResult University::dropRegistration(const std::string& studentId, const std::string& courseCode) {
    const std::string sid = text::normalizeId(studentId);
    const std::string code = text::normalizeId(courseCode);
    if (!registrations_.remove(sid, code)) {
        return OpResult::failure(sid + " is not registered in " + code + ".");
    }
    return OpResult::success("Registration " + sid + " -> " + code + " dropped.");
}

// ===========================================================================
// Exams
// ===========================================================================
OpResult University::addExam(const Exam& exam) {
    if (!courses_.contains(exam.courseCode())) {
        return OpResult::failure("Course " + exam.courseCode() + " does not exist - add the course first.");
    }
    if (!exams_.add(exam)) {
        return OpResult::failure("Exam ID " + exam.id() + " is already used.");
    }
    return OpResult::success("Exam " + exam.id() + " created for " + courses_.find(exam.courseCode())->label() +
                             ". It is unscheduled until you (re)generate the timetable.");
}

OpResult University::updateExam(const Exam& exam) {
    if (!courses_.contains(exam.courseCode())) {
        return OpResult::failure("Course " + exam.courseCode() + " does not exist.");
    }
    if (!exams_.update(exam)) {
        return OpResult::failure("No exam with ID " + exam.id() + ".");
    }
    return OpResult::success("Exam " + exam.id() + " updated.");
}

OpResult University::removeExam(const std::string& examId) {
    const std::string id = text::normalizeId(examId);
    if (!exams_.contains(id)) {
        return OpResult::failure("No exam with ID " + id + ".");
    }
    forgetExamInTimetables(id);
    exams_.remove(id);
    return OpResult::success("Exam " + id + " deleted (and removed from the timetable).");
}

void University::forgetExamInTimetables(const std::string& examId) {
    timetable_.unassign(examId);
    groupTimetable_.unassign(examId);
}

std::string University::suggestExamId(const std::string& courseCode, ExamType type) const {
    std::string base = "EX-" + text::normalizeId(courseCode);
    if (type == ExamType::Midterm) {
        base += "-MID";
    } else if (type == ExamType::Makeup) {
        base += "-MKP";
    }
    std::string candidate = base;
    for (int n = 2; exams_.contains(candidate); ++n) {
        candidate = base + "-" + std::to_string(n);
    }
    return candidate;
}

std::vector<const Exam*> University::examsOfCourse(const std::string& courseCode) const {
    const std::string code = text::normalizeId(courseCode);
    return exams_.where([&code](const Exam& e) { return e.courseCode() == code; });
}

std::vector<const Exam*> University::examsOfStudent(const std::string& studentId) const {
    std::vector<const Exam*> out;
    for (const std::string& code : registrations_.coursesOf(studentId)) {
        const std::vector<const Exam*> forCourse = examsOfCourse(code);
        out.insert(out.end(), forCourse.begin(), forCourse.end());
    }
    std::sort(out.begin(), out.end(), [](const Exam* a, const Exam* b) { return a->id() < b->id(); });
    return out;
}

std::vector<std::string> University::studentsOfExam(const std::string& examId) const {
    const Exam* exam = exams_.find(text::normalizeId(examId));
    if (exam == nullptr) {
        return {};
    }
    return registrations_.studentsIn(exam->courseCode());
}

std::string University::courseTitle(const std::string& courseCode) const {
    const Course* c = courses_.find(courseCode);
    return c == nullptr ? "(unknown course)" : c->title();
}

std::string University::examLabel(const std::string& examId) const {
    const Exam* exam = exams_.find(examId);
    if (exam == nullptr) {
        return examId + " (deleted)";
    }
    std::string label = exam->courseCode() + " " + courseTitle(exam->courseCode());
    if (exam->type() != ExamType::Final) {
        label += " [" + toString(exam->type()) + "]";
    }
    return label;
}

// ===========================================================================
// Conflict graph
// ===========================================================================
ConflictGraph University::buildConflictGraph() const {
    return buildGraph(nullptr);
}

ConflictGraph University::buildConflictGraphFor(const std::set<std::string>& studentIds) const {
    return buildGraph(&studentIds);
}

ConflictGraph University::buildGraph(const std::set<std::string>* studentFilter) const {
    ConflictGraph graph;
    std::map<std::string, std::vector<int>> verticesOfCourse;

    // 1) Vertices: one per exam (exams are visited in ID order -> deterministic).
    for (const auto& entry : exams_) {
        const Exam& exam = entry.second;
        const std::vector<std::string> enrolled = registrations_.studentsIn(exam.courseCode());
        int count = static_cast<int>(enrolled.size());
        if (studentFilter != nullptr) {
            count = static_cast<int>(std::count_if(enrolled.begin(), enrolled.end(), [studentFilter](const std::string& s) {
                return studentFilter->count(s) > 0;
            }));
            if (count == 0) {
                continue; // nobody in the filtered group takes this exam
            }
        }
        const int v = graph.addVertex(exam.id(), examLabel(exam.id()), count);
        verticesOfCourse[exam.courseCode()].push_back(v);
    }

    // 2) Edges: every student's exams conflict pairwise (each student = a clique).
    for (const auto& entry : students_) {
        const std::string& sid = entry.first;
        if (studentFilter != nullptr && studentFilter->count(sid) == 0) {
            continue;
        }
        std::vector<int> mine;
        for (const std::string& code : registrations_.coursesOf(sid)) {
            const auto it = verticesOfCourse.find(code);
            if (it != verticesOfCourse.end()) {
                mine.insert(mine.end(), it->second.begin(), it->second.end());
            }
        }
        graph.noteStudentLoad(sid, static_cast<int>(mine.size()));
        for (std::size_t i = 0; i < mine.size(); ++i) {
            for (std::size_t j = i + 1; j < mine.size(); ++j) {
                graph.addConflict(mine[i], mine[j], sid);
            }
        }
    }
    return graph;
}

// ===========================================================================
// Timetable
// ===========================================================================
void University::applyColoring(const ConflictGraph& graph, const ColoringResult& result) {
    timetable_.clearAssignments();
    for (int v = 0; v < graph.vertexCount(); ++v) {
        timetable_.assign(graph.examId(v), result.colorOf[static_cast<std::size_t>(v)]);
    }
    timetable_.setGeneratedBy(result.strategyName, timeutil::utcTimestampNow());
}

TimetableStatus University::timetableStatus() const {
    TimetableStatus status;
    const ConflictGraph graph = buildConflictGraph();
    std::vector<int> slotOf(static_cast<std::size_t>(graph.vertexCount()), -1);
    status.totalExams = graph.vertexCount();
    for (int v = 0; v < graph.vertexCount(); ++v) {
        const int slot = timetable_.slotOf(graph.examId(v));
        slotOf[static_cast<std::size_t>(v)] = slot;
        if (slot < 0) {
            status.unscheduled.push_back(graph.examId(v));
            continue;
        }
        ++status.scheduled;
        const Exam* exam = exams_.find(graph.examId(v));
        const SlotInfo info = timetable_.config().slotInfo(slot);
        if (exam != nullptr && exam->durationMinutes() > info.period.lengthMinutes()) {
            status.tooLong.push_back(exam->id());
        }
    }
    for (const auto& clash : Scheduler::findClashes(graph, slotOf)) {
        status.clashes.emplace_back(graph.examId(clash.first), graph.examId(clash.second));
    }
    const ColoringMetrics metrics = Scheduler::measure(graph, slotOf, timetable_.config().periodsPerDay());
    status.slotsUsed = timetable_.slotsUsed();
    status.daysUsed = timetable_.daysUsed();
    status.sameDayPairs = metrics.sameDayPairs;
    return status;
}

std::vector<std::string> University::examsBlockingSlot(const std::string& examId, int slot) const {
    std::vector<std::string> blocking;
    const std::string id = text::normalizeId(examId);
    const Exam* exam = exams_.find(id);
    if (exam == nullptr) {
        return blocking;
    }
    std::set<std::string> mine;
    for (const std::string& s : registrations_.studentsIn(exam->courseCode())) {
        mine.insert(s);
    }
    for (const auto& entry : timetable_.assignments()) {
        if (entry.second != slot || entry.first == id) {
            continue;
        }
        for (const std::string& s : studentsOfExam(entry.first)) {
            if (mine.count(s) > 0) {
                blocking.push_back(entry.first);
                break;
            }
        }
    }
    return blocking;
}

OpResult University::moveExam(const std::string& examId, int slot) {
    const std::string id = text::normalizeId(examId);
    if (!exams_.contains(id)) {
        return OpResult::failure("No exam with ID " + id + ".");
    }
    if (slot < 0 || slot > 199) {
        return OpResult::failure("Slot number must be between 1 and 200.");
    }
    const std::vector<std::string> blocking = examsBlockingSlot(id, slot);
    if (!blocking.empty()) {
        return OpResult::failure("Cannot move " + id + " to slot " + std::to_string(slot + 1) +
                                 ": it shares students with " + text::join(blocking, ", ") + ".");
    }
    const int cap = timetable_.config().maxExamsPerSlot();
    if (cap > 0) {
        const auto bySlot = timetable_.examsBySlot();
        const auto it = bySlot.find(slot);
        const int already = it == bySlot.end() ? 0 : static_cast<int>(it->second.size());
        const bool alreadyThere = timetable_.slotOf(id) == slot;
        if (!alreadyThere && already >= cap) {
            return OpResult::failure("Slot " + std::to_string(slot + 1) + " is full (max " + std::to_string(cap) +
                                     " exams per slot).");
        }
    }
    timetable_.assign(id, slot);
    timetable_.markEdited();
    return OpResult::success(id + " moved to slot " + std::to_string(slot + 1) + " (" +
                             timetable_.config().slotInfo(slot).label() + "). No conflicts.");
}

// ===========================================================================
// Group (personal component)
// ===========================================================================
std::vector<const Student*> University::groupMembers() const {
    return students_.where([](const Student& s) { return s.isGroupMember(); });
}

std::set<std::string> University::groupMemberIds() const {
    std::set<std::string> ids;
    for (const Student* s : groupMembers()) {
        ids.insert(s->id());
    }
    return ids;
}

OpResult University::setGroupMembers(const std::vector<std::string>& studentIds) {
    std::set<std::string> wanted;
    for (const std::string& raw : studentIds) {
        const std::string id = text::normalizeId(raw);
        if (!students_.contains(id)) {
            return OpResult::failure("No student with ID " + id + ".");
        }
        wanted.insert(id);
    }
    if (wanted.empty() || wanted.size() > kGroupSize) {
        return OpResult::failure("A group has 1 to 3 different members.");
    }
    for (const std::string& id : students_.keys()) {
        Student updated = *students_.find(id);
        updated.setGroupMember(wanted.count(id) > 0);
        students_.update(updated);
    }
    groupTimetable_.clearAssignments();
    return OpResult::success("Group set: " + text::join(std::vector<std::string>(wanted.begin(), wanted.end()), ", ") +
                             ".");
}

void University::clearAll() {
    students_.clear();
    courses_.clear();
    exams_.clear();
    registrations_.clear();
    timetable_ = Timetable();
    groupTimetable_ = Timetable();
}
