#include "SeedData.h"

#include "TextUtils.h"
#include "University.h"

#include <array>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct CourseSeed {
    const char* code;
    const char* title;
    int credits;
    const char* department;
    int examMinutes;
};

const CourseSeed kCourses[] = {
    {"CS101", "Introduction to Programming", 3, "Computer Science", 120},
    {"CS201", "Data Structures", 3, "Computer Science", 120},
    {"CS210", "Object-Oriented Programming", 3, "Computer Science", 120},
    {"CS220", "Computer Organization", 3, "Computer Science", 90},
    {"CS310", "Algorithms", 3, "Computer Science", 120},
    {"CS320", "Database Systems", 3, "Computer Science", 120},
    {"CS330", "Operating Systems", 3, "Computer Science", 120},
    {"CS340", "Computer Networks", 3, "Computer Science", 90},
    {"CS350", "Software Engineering", 3, "Computer Science", 90},
    {"CS360", "Artificial Intelligence", 3, "Computer Science", 120},
    {"MATH101", "Calculus I", 4, "Mathematics", 120},
    {"MATH201", "Linear Algebra", 3, "Mathematics", 120},
    {"MATH210", "Discrete Mathematics", 3, "Mathematics", 120},
    {"STAT230", "Probability and Statistics", 3, "Mathematics", 120},
    {"PHYS101", "General Physics I", 4, "Physics", 120},
    {"ENGL201", "Technical Writing", 2, "Humanities", 90},
};

// Core courses per year group (a student takes 3 of the 4, plus electives).
const std::array<std::array<const char*, 4>, 4> kCoreByYear = {{
    {{"CS101", "MATH101", "PHYS101", "ENGL201"}},
    {{"CS201", "CS210", "MATH210", "MATH201"}},
    {{"CS310", "CS220", "STAT230", "CS320"}},
    {{"CS330", "CS340", "CS350", "CS360"}},
}};

struct StudentSeed {
    const char* name;
    const char* major;
    int year;
};

const StudentSeed kStudents[] = {
    {"Rami Haddad", "Computer Science", 1},      {"Maya Khoury", "Computer Science", 1},
    {"Omar Saleh", "Computer Engineering", 1},   {"Nour El Amine", "Mathematics", 1},
    {"Karim Aoun", "Computer Science", 1},       {"Lina Mansour", "Computer Engineering", 1},
    {"Hadi Farah", "Computer Science", 1},       {"Yara Nassif", "Computer Science", 2},
    {"Jad Chamoun", "Computer Engineering", 2},  {"Rana Tannous", "Mathematics", 2},
    {"Ziad Hamdan", "Computer Science", 2},      {"Mira Daher", "Computer Science", 2},
    {"Tarek Sleiman", "Computer Engineering", 2}, {"Dana Ghanem", "Computer Science", 2},
    {"Elie Rizk", "Computer Science", 2},        {"Joelle Azar", "Computer Science", 3},
    {"Sami Abboud", "Computer Engineering", 3},  {"Hiba Kassem", "Mathematics", 3},
    {"Nadim Fakhoury", "Computer Science", 3},   {"Rita Moussa", "Computer Science", 3},
    {"Bilal Itani", "Computer Engineering", 3},  {"Celine Bou Saab", "Computer Science", 3},
    {"Ahmad Zein", "Computer Science", 3},       {"Lara Hajj", "Computer Science", 4},
    {"Majd Karam", "Computer Engineering", 4},   {"Sara Issa", "Mathematics", 4},
    {"Fouad Harb", "Computer Science", 4},       {"Tala Sfeir", "Computer Science", 4},
    {"Wael Najjar", "Computer Engineering", 4},  {"Reem Atallah", "Computer Science", 4},
};

// Electives per year group: retakes from the year below or courses from the year above.
const std::array<std::vector<const char*>, 4> kElectivesByYear = {{
    {"MATH210", "CS201", "CS210"},
    {"MATH101", "STAT230", "CS220", "PHYS101"},
    {"CS210", "MATH201", "CS330", "CS360"},
    {"CS320", "STAT230", "CS310", "ENGL201"},
}};

// Portable "random number below n": std::mt19937 is identical everywhere,
// unlike std::uniform_int_distribution, whose output differs between compilers.
std::size_t below(std::mt19937& rng, std::size_t n) {
    return static_cast<std::size_t>(rng() % static_cast<std::mt19937::result_type>(n));
}

void must(const OpResult& result) {
    if (!result.ok) {
        throw std::logic_error("starter data error: " + result.message);
    }
}

// =========================================================================
// OUR GROUP - personal component data.
// Each member's real courses and the OFFICIAL exam date/time published by
// the university. Edit this table (or use menu 7 in the program).
// =========================================================================
struct MemberSeed {
    const char* id;
    const char* name;
    const char* major;
    int year;
};

struct GroupExamSeed {
    const char* courseCode;
    const char* courseTitle;
    const char* department;
    const char* officialDate; // YYYY-MM-DD
    const char* start;        // HH:MM
    const char* end;          // HH:MM
    const char* takenBy;      // member IDs separated by spaces
};

const MemberSeed kGroupMembers[] = {
    {"S2001", "Malek Nasser", "Computer Engineering", 4},
    {"S2002", "Hussein Ayash", "Computer Engineering", 4},
    {"S2003", "Karl Saab", "Computer Engineering", 4},
};

// Sample final exams for a three-person study group.
// Titles from the LAU academic catalog. takenBy: S2001 Malek, S2002 Hussein, S2003 Karl.
const GroupExamSeed kGroupExams[] = {
    {"COE546", "Machine Learning", "Computer Engineering", "2026-12-09", "17:00", "19:00", "S2001"},
    {"COE414", "Operating Systems", "Computer Engineering", "2026-12-11", "14:45", "16:45", "S2002 S2003"},
    {"COE418", "Database Systems", "Computer Engineering", "2026-12-15", "17:00", "19:00", "S2001 S2002 S2003"},
    {"COE423", "Computer Architecture", "Computer Engineering", "2026-12-17", "12:30", "14:30", "S2001 S2002 S2003"},
    {"ELE537", "Communication Systems", "Electrical Engineering", "2026-12-17", "14:45", "16:45", "S2001 S2002 S2003"},
};

} // namespace

void SeedData::populate(University& university, unsigned seed) {
    university.clearAll();

    for (const CourseSeed& c : kCourses) {
        must(university.addCourse(Course(c.code, c.title, c.credits, c.department)));
        must(university.addExam(Exam(university.suggestExamId(c.code, ExamType::Final), c.code, ExamType::Final,
                                     c.examMinutes)));
    }

    std::mt19937 rng(seed);
    int number = 1001;
    for (const StudentSeed& s : kStudents) {
        const std::string id = "S" + std::to_string(number++);
        must(university.addStudent(Student(id, s.name, s.major, s.year)));

        // 3 of the 4 core courses of their year...
        const auto& core = kCoreByYear[static_cast<std::size_t>(s.year - 1)];
        const std::size_t skip = below(rng, core.size());
        for (std::size_t i = 0; i < core.size(); ++i) {
            if (i != skip) {
                must(university.registerStudent(id, core[i]));
            }
        }
        // ...plus 1-2 electives (skipping ones they already have).
        const auto& pool = kElectivesByYear[static_cast<std::size_t>(s.year - 1)];
        const std::size_t electives = 1 + below(rng, 2);
        for (std::size_t added = 0, guard = 0; added < electives && guard < 20; ++guard) {
            const char* pick = pool[below(rng, pool.size())];
            if (!university.registrations().contains(id, pick)) {
                must(university.registerStudent(id, pick));
                ++added;
            }
        }
    }

    addOurGroup(university);
}

void SeedData::addOurGroup(University& university) {
    std::vector<std::string> memberIds;
    for (const MemberSeed& m : kGroupMembers) {
        if (!university.students().contains(m.id)) {
            must(university.addStudent(Student(m.id, m.name, m.major, m.year)));
        }
        memberIds.emplace_back(m.id);
    }
    must(university.setGroupMembers(memberIds));

    for (const GroupExamSeed& g : kGroupExams) {
        if (!university.courses().contains(g.courseCode)) {
            must(university.addCourse(Course(g.courseCode, g.courseTitle, 3, g.department)));
        }
        std::vector<const Exam*> exams = university.examsOfCourse(g.courseCode);
        if (exams.empty()) {
            must(university.addExam(Exam(university.suggestExamId(g.courseCode, ExamType::Final), g.courseCode,
                                         ExamType::Final, 120)));
            exams = university.examsOfCourse(g.courseCode);
        }
        OfficialSlot official;
        if (!Date::tryParse(g.officialDate, official.date) || !timeutil::tryParseClock(g.start, official.startMinutes) ||
            !timeutil::tryParseClock(g.end, official.endMinutes)) {
            throw std::logic_error(std::string("bad official date/time for ") + g.courseCode);
        }
        Exam updated = *exams.front();
        updated.setOfficialSlot(official);
        must(university.updateExam(updated));

        for (const std::string& member : text::split(g.takenBy, ' ')) {
            if (!member.empty() && !university.registrations().contains(member, g.courseCode)) {
                must(university.registerStudent(member, g.courseCode));
            }
        }
    }
}
