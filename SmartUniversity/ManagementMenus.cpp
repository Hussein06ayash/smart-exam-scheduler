// ConsoleApp - students, courses, registrations and exams (add / view / modify / delete).
#include "ConsoleApp.h"

#include "ReportBuilder.h"
#include "TablePrinter.h"
#include "TextUtils.h"

#include <algorithm>
#include <ostream>

namespace {

// Shared "find something" prompt: exact ID, or a search term that matches
// one record (auto-selected) or several (pick from a numbered list).
template <typename T, typename Matcher, typename Lister>
const T* pickEntity(ConsoleInput& input, std::ostream& out, const Repository<T>& repo, const std::string& prompt,
                    const std::string& what, Matcher matches, Lister listAll) {
    for (;;) {
        const std::string query = input.readLine(prompt + " (ID or search text, ? = list all, Enter = cancel): ");
        if (query.empty()) {
            return nullptr;
        }
        if (query == "?") {
            listAll();
            continue;
        }
        if (const T* exact = repo.find(text::normalizeId(query))) {
            out << "  -> " << exact->summary() << "\n";
            return exact;
        }
        const std::vector<const T*> found = repo.where([&](const T& item) { return matches(item, query); });
        if (found.empty()) {
            out << "  ! No " << what << " matches \"" << query << "\". Try again or type ? to list all.\n";
            continue;
        }
        if (found.size() == 1) {
            out << "  -> " << found.front()->summary() << "\n";
            return found.front();
        }
        const std::size_t shown = std::min<std::size_t>(found.size(), 15);
        for (std::size_t i = 0; i < shown; ++i) {
            out << "    " << text::padLeft(std::to_string(i + 1), 2) << "  " << found[i]->summary() << "\n";
        }
        if (found.size() > shown) {
            out << "    ... " << (found.size() - shown) << " more - type more letters to narrow it down\n";
        }
        const std::optional<int> n =
            input.readInt("  Pick a number (Enter = search again): ", 1, static_cast<int>(shown), true);
        if (n) {
            return found[static_cast<std::size_t>(*n - 1)];
        }
    }
}

} // namespace

const Student* ConsoleApp::pickStudent(const std::string& prompt) {
    return pickEntity<Student>(
        input_, out_, university_.students(), prompt, "student",
        [](const Student& s, const std::string& q) {
            return text::containsIgnoreCase(s.name(), q) || text::containsIgnoreCase(s.id(), q);
        },
        [this] { listStudents(); });
}

const Course* ConsoleApp::pickCourse(const std::string& prompt) {
    return pickEntity<Course>(
        input_, out_, university_.courses(), prompt, "course",
        [](const Course& c, const std::string& q) {
            return text::containsIgnoreCase(c.title(), q) || text::containsIgnoreCase(c.code(), text::normalizeId(q));
        },
        [this] { listCourses(); });
}

const Exam* ConsoleApp::pickExam(const std::string& prompt) {
    return pickEntity<Exam>(
        input_, out_, university_.exams(), prompt, "exam",
        [this](const Exam& e, const std::string& q) {
            return text::containsIgnoreCase(e.id(), text::normalizeId(q)) ||
                   text::containsIgnoreCase(university_.examLabel(e.id()), q);
        },
        [this] { listExams(); });
}

// ===========================================================================
// Students
// ===========================================================================
void ConsoleApp::studentsMenu() {
    for (;;) {
        const int choice = showMenu("STUDENTS  (" + std::to_string(university_.students().size()) + " on record)",
                                    {"List all students", "View a student (courses + exam timetable)", "Add a student",
                                     "Modify a student", "Delete a student", "Search students by name or major"});
        switch (choice) {
        case 0: return;
        case 1: listStudents(); break;
        case 2: viewStudent(); break;
        case 3: addStudent(); break;
        case 4: modifyStudent(); break;
        case 5: deleteStudent(); break;
        case 6: searchStudents(); break;
        default: break;
        }
        input_.pause();
    }
}

void ConsoleApp::listStudents() {
    TablePrinter t({"ID", "Name", "Major", "Year", "Courses", "Group"});
    t.align(3, TablePrinter::Align::Right).align(4, TablePrinter::Align::Right);
    for (const Student* s : university_.students().all()) {
        t.addRow({s->id(), s->name(), s->major(), std::to_string(s->year()),
                  std::to_string(university_.registrations().countForStudent(s->id())), s->isGroupMember() ? "yes" : ""});
    }
    out_ << "\n" << t.render() << "  " << text::plural(t.rowCount(), "student", "students") << "\n";
}

void ConsoleApp::viewStudent() {
    const Student* s = pickStudent("  Student");
    if (s == nullptr) {
        return;
    }
    out_ << "\n  " << s->summary() << "\n\n";
    const std::vector<std::string> courses = university_.registrations().coursesOf(s->id());
    TablePrinter t({"Course", "Title", "Credits"});
    t.align(2, TablePrinter::Align::Right);
    int credits = 0;
    for (const std::string& code : courses) {
        const Course* c = university_.courses().find(code);
        credits += c->credits();
        t.addRow({code, c->title(), std::to_string(c->credits())});
    }
    out_ << t.render() << "  " << courses.size() << " course(s), " << credits << " credits\n\n";
    out_ << ReportBuilder::studentTimetable(university_, university_.timetable(), s->id());
}

std::optional<std::string> ConsoleApp::addStudent() {
    printTitle("ADD A STUDENT");
    const std::string suggested = university_.suggestStudentId();
    std::string id = text::normalizeId(input_.readLine("  Student ID (Enter = " + suggested + "): "));
    if (id.empty()) {
        id = suggested;
    }
    while (!text::isValidId(id) || university_.students().contains(id)) {
        out_ << (university_.students().contains(id) ? "  ! That ID is already taken.\n"
                                                      : "  ! IDs use 2-16 letters/digits, e.g. S1050.\n");
        id = text::normalizeId(input_.readLine("  Student ID (Enter = cancel): "));
        if (id.empty()) {
            return std::nullopt;
        }
    }
    const std::optional<std::string> name = input_.readText(
        "  Full name (Enter = cancel): ", [](const std::string& v) { return text::isValidPersonName(v); },
        "Names use letters, spaces, '.', '-' or apostrophes (max 60).", true);
    if (!name) {
        return std::nullopt;
    }
    const std::optional<std::string> major = input_.readText(
        "  Major (e.g. Computer Science): ", [](const std::string& v) { return text::isPrintableText(v, 40); },
        "Major must be 1-40 characters.", true);
    if (!major) {
        return std::nullopt;
    }
    const std::optional<int> year = input_.readInt("  Year of study (1-6): ", Student::kMinYear, Student::kMaxYear, true);
    if (!year) {
        return std::nullopt;
    }
    const OpResult result = university_.addStudent(Student(id, *name, *major, *year));
    report(result);
    if (!result.ok) {
        return std::nullopt;
    }
    if (input_.confirm("  Register " + *name + " in courses now?")) {
        while (const Course* c = pickCourse("  Course to add")) {
            report(university_.registerStudent(id, c->code()));
        }
    }
    return id;
}

void ConsoleApp::modifyStudent() {
    const Student* found = pickStudent("  Student to modify");
    if (found == nullptr) {
        return;
    }
    Student updated = *found;
    out_ << "  (The ID " << updated.id() << " cannot change - registrations.json refers to it.)\n";
    const std::optional<std::string> name = input_.readText(
        "  New name (Enter = keep \"" + updated.name() + "\"): ",
        [](const std::string& v) { return text::isValidPersonName(v); }, "Invalid name.", true);
    if (name) {
        updated.setName(*name);
    }
    const std::optional<std::string> major = input_.readText(
        "  New major (Enter = keep \"" + updated.major() + "\"): ",
        [](const std::string& v) { return text::isPrintableText(v, 40); }, "Major must be 1-40 characters.", true);
    if (major) {
        updated.setMajor(*major);
    }
    const std::optional<int> year =
        input_.readInt("  New year (Enter = keep " + std::to_string(updated.year()) + "): ", 1, 6, true);
    if (year) {
        updated.setYear(*year);
    }
    report(university_.updateStudent(updated));
}

void ConsoleApp::deleteStudent() {
    const Student* s = pickStudent("  Student to delete");
    if (s == nullptr) {
        return;
    }
    const std::string id = s->id();
    out_ << "  " << s->name() << " has " << university_.registrations().countForStudent(id)
         << " registration(s); they will be removed too.\n";
    if (input_.confirm("  Delete " + s->name() + "?")) {
        report(university_.removeStudent(id));
        out_ << "  Tip: check the timetable (menu 5 > 6) - removing students can only remove conflicts.\n";
    } else {
        out_ << "  Cancelled.\n";
    }
}

void ConsoleApp::searchStudents() {
    const std::string q = input_.readLine("  Search text (name or major): ");
    if (q.empty()) {
        return;
    }
    const auto found = university_.students().where([&q](const Student& s) {
        return text::containsIgnoreCase(s.name(), q) || text::containsIgnoreCase(s.major(), q);
    });
    if (found.empty()) {
        out_ << "  No student matches \"" << q << "\".\n";
        return;
    }
    TablePrinter t({"ID", "Name", "Major", "Year"});
    for (const Student* s : found) {
        t.addRow({s->id(), s->name(), s->major(), std::to_string(s->year())});
    }
    out_ << t.render();
}

// ===========================================================================
// Courses
// ===========================================================================
void ConsoleApp::coursesMenu() {
    for (;;) {
        const int choice = showMenu("COURSES  (" + std::to_string(university_.courses().size()) + " offered)",
                                    {"List all courses", "View a course (class list + exams)", "Add a course",
                                     "Modify a course", "Delete a course"});
        switch (choice) {
        case 0: return;
        case 1: listCourses(); break;
        case 2: viewCourse(); break;
        case 3: addCourse(); break;
        case 4: modifyCourse(); break;
        case 5: deleteCourse(); break;
        default: break;
        }
        input_.pause();
    }
}

void ConsoleApp::listCourses() {
    TablePrinter t({"Code", "Title", "Department", "Credits", "Students", "Exams"});
    t.align(3, TablePrinter::Align::Right).align(4, TablePrinter::Align::Right).align(5, TablePrinter::Align::Right);
    for (const Course* c : university_.courses().all()) {
        t.addRow({c->code(), c->title(), c->department(), std::to_string(c->credits()),
                  std::to_string(university_.registrations().countForCourse(c->code())),
                  std::to_string(university_.examsOfCourse(c->code()).size())});
    }
    out_ << "\n" << t.render() << "  " << text::plural(t.rowCount(), "course", "courses") << "\n";
}

void ConsoleApp::viewCourse() {
    const Course* c = pickCourse("  Course");
    if (c == nullptr) {
        return;
    }
    out_ << "\n  " << c->summary() << "\n\n";
    const std::vector<std::string> students = university_.registrations().studentsIn(c->code());
    TablePrinter t({"#", "Student", "Name", "Year"});
    t.align(0, TablePrinter::Align::Right);
    int n = 0;
    for (const std::string& sid : students) {
        const Student* s = university_.students().find(sid);
        t.addRow({std::to_string(++n), sid, s->name(), std::to_string(s->year())});
    }
    out_ << "  Class list:\n" << t.render();
    out_ << "\n  Exams for this course:\n";
    const std::vector<const Exam*> exams = university_.examsOfCourse(c->code());
    if (exams.empty()) {
        out_ << "    (none - create one in menu 4)\n";
    }
    for (const Exam* e : exams) {
        out_ << "    " << e->summary() << "\n";
    }
}

std::optional<std::string> ConsoleApp::addCourse(const std::string& presetCode) {
    printTitle("ADD A COURSE");
    std::string code = presetCode;
    if (code.empty()) {
        const std::optional<std::string> entered = input_.readText(
            "  Course code, e.g. CS205 (Enter = cancel): ",
            [this](const std::string& v) {
                const std::string c = text::normalizeId(v);
                return text::isValidId(c, 3, 12) && !university_.courses().contains(c);
            },
            "Use 3-12 letters/digits, and the code must not exist yet.", true);
        if (!entered) {
            return std::nullopt;
        }
        code = text::normalizeId(*entered);
    }
    const std::optional<std::string> title = input_.readText(
        "  Course title (Enter = cancel): ", [](const std::string& v) { return text::isPrintableText(v, 60); },
        "Title must be 1-60 characters.", true);
    if (!title) {
        return std::nullopt;
    }
    const std::optional<int> credits = input_.readInt("  Credits (0-6, Enter = 3): ", 0, Course::kMaxCredits, true);
    const std::optional<std::string> dept = input_.readText(
        "  Department (Enter = Computer Science): ", [](const std::string& v) { return text::isPrintableText(v, 40); },
        "Department must be 1-40 characters.", true);
    const OpResult result =
        university_.addCourse(Course(code, *title, credits.value_or(3), dept.value_or("Computer Science")));
    report(result);
    if (!result.ok) {
        return std::nullopt;
    }
    if (presetCode.empty() && input_.confirm("  Create the final exam for " + code + " now?")) {
        createExam(code);
    }
    return code;
}

void ConsoleApp::modifyCourse() {
    const Course* found = pickCourse("  Course to modify");
    if (found == nullptr) {
        return;
    }
    Course updated = *found;
    const std::optional<std::string> title = input_.readText(
        "  New title (Enter = keep \"" + updated.title() + "\"): ",
        [](const std::string& v) { return text::isPrintableText(v, 60); }, "Title must be 1-60 characters.", true);
    if (title) {
        updated.setTitle(*title);
    }
    const std::optional<int> credits =
        input_.readInt("  New credits (Enter = keep " + std::to_string(updated.credits()) + "): ", 0, 6, true);
    if (credits) {
        updated.setCredits(*credits);
    }
    const std::optional<std::string> dept = input_.readText(
        "  New department (Enter = keep \"" + updated.department() + "\"): ",
        [](const std::string& v) { return text::isPrintableText(v, 40); }, "Department must be 1-40 characters.", true);
    if (dept) {
        updated.setDepartment(*dept);
    }
    report(university_.updateCourse(updated));
}

void ConsoleApp::deleteCourse() {
    const Course* c = pickCourse("  Course to delete");
    if (c == nullptr) {
        return;
    }
    const std::string code = c->code();
    out_ << "  Deleting " << c->label() << " also removes " << university_.examsOfCourse(code).size() << " exam(s) and "
         << university_.registrations().countForCourse(code) << " registration(s).\n";
    if (input_.confirm("  Continue?")) {
        report(university_.removeCourse(code));
    } else {
        out_ << "  Cancelled.\n";
    }
}

// ===========================================================================
// Registrations
// ===========================================================================
void ConsoleApp::registrationsMenu() {
    for (;;) {
        const int choice =
            showMenu("REGISTRATIONS  (" + std::to_string(university_.registrations().size()) + " student-course links)",
                     {"Register a student in course(s)", "Drop a registration", "Show the courses of a student",
                      "Show the class list of a course", "List all registrations (grouped by student)"});
        switch (choice) {
        case 0: return;
        case 1: registerStudent(); break;
        case 2: dropRegistration(); break;
        case 3: showCoursesOfStudent(); break;
        case 4: showClassList(); break;
        case 5: listRegistrations(); break;
        default: break;
        }
        input_.pause();
    }
}

void ConsoleApp::registerStudent() {
    const Student* s = pickStudent("  Student");
    if (s == nullptr) {
        return;
    }
    const std::string sid = s->id();
    out_ << "  Currently registered in: " << text::join(university_.registrations().coursesOf(sid), ", ") << "\n";
    while (const Course* c = pickCourse("  Add course")) {
        report(university_.registerStudent(sid, c->code()));
    }
    out_ << "  Note: new registrations can create new exam conflicts - the main menu shows if the timetable\n"
            "  is still valid.\n";
}

void ConsoleApp::dropRegistration() {
    const Student* s = pickStudent("  Student");
    if (s == nullptr) {
        return;
    }
    const std::string sid = s->id();
    const std::vector<std::string> courses = university_.registrations().coursesOf(sid);
    if (courses.empty()) {
        out_ << "  " << s->name() << " has no registrations.\n";
        return;
    }
    for (std::size_t i = 0; i < courses.size(); ++i) {
        out_ << "    " << (i + 1) << "  " << courses[i] << "  " << university_.courseTitle(courses[i]) << "\n";
    }
    const std::optional<int> n =
        input_.readInt("  Drop which one? (Enter = cancel): ", 1, static_cast<int>(courses.size()), true);
    if (n) {
        report(university_.dropRegistration(sid, courses[static_cast<std::size_t>(*n - 1)]));
    }
}

void ConsoleApp::showCoursesOfStudent() {
    const Student* s = pickStudent("  Student");
    if (s == nullptr) {
        return;
    }
    TablePrinter t({"Course", "Title", "Exam(s)"});
    for (const std::string& code : university_.registrations().coursesOf(s->id())) {
        std::vector<std::string> ids;
        for (const Exam* e : university_.examsOfCourse(code)) {
            ids.push_back(e->id());
        }
        t.addRow({code, university_.courseTitle(code), ids.empty() ? "-" : text::join(ids, ", ")});
    }
    out_ << "\n  " << s->name() << ":\n" << t.render();
}

void ConsoleApp::showClassList() {
    const Course* c = pickCourse("  Course");
    if (c == nullptr) {
        return;
    }
    const std::vector<std::string> students = university_.registrations().studentsIn(c->code());
    out_ << "\n  " << c->label() << " - " << students.size() << " student(s)\n";
    for (const std::string& sid : students) {
        out_ << "    " << sid << "  " << university_.students().find(sid)->name() << "\n";
    }
}

void ConsoleApp::listRegistrations() {
    TablePrinter t({"Student", "Name", "#", "Courses"});
    t.align(2, TablePrinter::Align::Right).maxWidth(3, 56);
    for (const Student* s : university_.students().all()) {
        const std::vector<std::string> courses = university_.registrations().coursesOf(s->id());
        t.addRow({s->id(), s->name(), std::to_string(courses.size()), text::join(courses, ", ")});
    }
    out_ << "\n" << t.render() << "  Total registrations: " << university_.registrations().size() << "\n";
}

// ===========================================================================
// Exams
// ===========================================================================
void ConsoleApp::examsMenu() {
    for (;;) {
        const int choice = showMenu("EXAMS  (" + std::to_string(university_.exams().size()) + " exams)",
                                    {"List all exams", "View an exam (students + conflicts)", "Create an exam",
                                     "Modify an exam", "Delete an exam"});
        switch (choice) {
        case 0: return;
        case 1: listExams(); break;
        case 2: viewExam(); break;
        case 3: createExam(); break;
        case 4: modifyExam(); break;
        case 5: deleteExam(); break;
        default: break;
        }
        input_.pause();
    }
}

void ConsoleApp::listExams() {
    TablePrinter t({"Exam", "Course", "Type", "Min", "Students", "Slot", "Official date"});
    t.align(3, TablePrinter::Align::Right).align(4, TablePrinter::Align::Right).maxWidth(1, 34);
    for (const Exam* e : university_.exams().all()) {
        const int slot = university_.timetable().slotOf(e->id());
        t.addRow({e->id(), university_.examLabel(e->id()), toString(e->type()), std::to_string(e->durationMinutes()),
                  std::to_string(university_.studentsOfExam(e->id()).size()), slot < 0 ? "-" : "S" + std::to_string(slot + 1),
                  e->hasOfficialSlot() ? e->officialSlot().label() : ""});
    }
    out_ << "\n" << t.render() << "  " << text::plural(t.rowCount(), "exam", "exams") << "\n";
}

void ConsoleApp::viewExam() {
    const Exam* e = pickExam("  Exam");
    if (e == nullptr) {
        return;
    }
    out_ << "\n  " << e->summary() << "\n";
    const ConflictGraph graph = university_.buildConflictGraph();
    out_ << ReportBuilder::examConflicts(university_, graph, e->id());
    const std::vector<std::string> students = university_.studentsOfExam(e->id());
    out_ << "\n  Students sitting this exam (" << students.size() << "): "
         << ReportBuilder::names(university_, students, 40) << "\n";
}

std::optional<OfficialSlot> ConsoleApp::askOfficialSlot(const std::string& examId) {
    out_ << "  Official date/time published by the university for " << examId << ":\n";
    const std::optional<Date> date = input_.readDate("    Date YYYY-MM-DD (Enter = skip): ", true);
    if (!date) {
        return std::nullopt;
    }
    for (;;) {
        OfficialSlot slot;
        slot.date = *date;
        slot.startMinutes = input_.readClock("    Start time HH:MM: ", false).value();
        slot.endMinutes = input_.readClock("    End time HH:MM  : ", false).value();
        if (slot.endMinutes > slot.startMinutes) {
            return slot;
        }
        out_ << "  ! The end time must be after the start time.\n";
    }
}

std::optional<std::string> ConsoleApp::createExam(const std::string& presetCourse) {
    std::string code = presetCourse;
    if (code.empty()) {
        const Course* c = pickCourse("  Course for the exam");
        if (c == nullptr) {
            return std::nullopt;
        }
        code = c->code();
    }
    ExamType type = ExamType::Final;
    for (;;) {
        const std::string t = input_.readLine("  Type - F)inal, M)idterm, K) makeup (Enter = Final): ");
        if (t.empty() || tryParseExamType(t == "k" || t == "K" ? "makeup" : t, type)) {
            break;
        }
        out_ << "  ! Type F, M or K.\n";
    }
    const std::string suggested = university_.suggestExamId(code, type);
    std::string id = text::normalizeId(input_.readLine("  Exam ID (Enter = " + suggested + "): "));
    if (id.empty()) {
        id = suggested;
    }
    if (!text::isValidId(id, 2, 20)) {
        out_ << "  ! Invalid exam ID - using " << suggested << "\n";
        id = suggested;
    }
    const std::optional<int> minutes = input_.readInt("  Duration in minutes (30-300, Enter = 120): ", Exam::kMinDuration,
                                                      Exam::kMaxDuration, true);
    Exam exam(id, code, type, minutes.value_or(120));
    if (const std::optional<OfficialSlot> official = askOfficialSlot(id)) {
        exam.setOfficialSlot(*official);
    }
    const OpResult result = university_.addExam(exam);
    report(result);
    if (!result.ok) {
        return std::nullopt;
    }
    return id;
}

void ConsoleApp::modifyExam() {
    const Exam* found = pickExam("  Exam to modify");
    if (found == nullptr) {
        return;
    }
    Exam updated = *found;
    const std::string t = input_.readLine("  New type F/M/K (Enter = keep " + toString(updated.type()) + "): ");
    ExamType type = updated.type();
    if (!t.empty() && tryParseExamType(t == "k" || t == "K" ? "makeup" : t, type)) {
        updated.setType(type);
    }
    const std::optional<int> minutes = input_.readInt(
        "  New duration in minutes (Enter = keep " + std::to_string(updated.durationMinutes()) + "): ", 30, 300, true);
    if (minutes) {
        updated.setDurationMinutes(*minutes);
    }
    if (input_.confirm("  Move it to a different course?")) {
        if (const Course* c = pickCourse("  New course")) {
            updated.setCourseCode(c->code());
            out_ << "  (Its students - and therefore its conflicts - now come from " << c->code() << ".)\n";
        }
    }
    out_ << "  Official slot now: " << (updated.hasOfficialSlot() ? updated.officialSlot().label() : "none") << "\n";
    if (input_.confirm("  Change the official date/time?")) {
        if (const std::optional<OfficialSlot> official = askOfficialSlot(updated.id())) {
            updated.setOfficialSlot(*official);
        } else if (input_.confirm("  Remove the official date/time?")) {
            updated.clearOfficialSlot();
        }
    }
    report(university_.updateExam(updated));
}

void ConsoleApp::deleteExam() {
    const Exam* e = pickExam("  Exam to delete");
    if (e == nullptr) {
        return;
    }
    const std::string id = e->id();
    if (input_.confirm("  Delete " + id + " (" + university_.examLabel(id) + ")?")) {
        report(university_.removeExam(id));
    } else {
        out_ << "  Cancelled.\n";
    }
}
