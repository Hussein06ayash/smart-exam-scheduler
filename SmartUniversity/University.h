#pragma once
// ---------------------------------------------------------------------------
// University - the model of the whole system (students, courses,
// registrations, exams, timetables) and the ONLY place that changes it.
//
// Every change goes through a method that validates input and keeps the data
// consistent: e.g. deleting a course also deletes its exams, its
// registrations and its timetable entries, so the JSON files can never point
// at something that no longer exists.
// ---------------------------------------------------------------------------
#include "ColoringStrategies.h"
#include "ConflictGraph.h"
#include "Course.h"
#include "Exam.h"
#include "Registration.h"
#include "Repository.h"
#include "Student.h"
#include "Timetable.h"

#include <set>
#include <string>
#include <utility>
#include <vector>

struct OpResult {
    bool ok = true;
    std::string message;

    static OpResult success(const std::string& message) { return {true, message}; }
    static OpResult failure(const std::string& message) { return {false, message}; }
};

// Live health check of a timetable against the CURRENT data.
struct TimetableStatus {
    int totalExams = 0;
    int scheduled = 0;
    int slotsUsed = 0;
    int daysUsed = 0;
    int sameDayPairs = 0;
    std::vector<std::string> unscheduled;                       // exams with no slot yet
    std::vector<std::pair<std::string, std::string>> clashes;   // conflicting exams in the same slot
    std::vector<std::string> tooLong;                           // exam longer than its period

    bool isValid() const noexcept { return unscheduled.empty() && clashes.empty(); }
};

class University {
public:
    // ---- students ----
    const Repository<Student>& students() const noexcept { return students_; }
    OpResult addStudent(const Student& student);
    OpResult updateStudent(const Student& student);
    OpResult removeStudent(const std::string& studentId);
    std::string suggestStudentId() const;

    // ---- courses ----
    const Repository<Course>& courses() const noexcept { return courses_; }
    OpResult addCourse(const Course& course);
    OpResult updateCourse(const Course& course);
    OpResult removeCourse(const std::string& courseCode);

    // ---- registrations ----
    const RegistrationBook& registrations() const noexcept { return registrations_; }
    OpResult registerStudent(const std::string& studentId, const std::string& courseCode);
    OpResult dropRegistration(const std::string& studentId, const std::string& courseCode);

    // ---- exams ----
    const Repository<Exam>& exams() const noexcept { return exams_; }
    OpResult addExam(const Exam& exam);
    OpResult updateExam(const Exam& exam);
    OpResult removeExam(const std::string& examId);
    std::string suggestExamId(const std::string& courseCode, ExamType type) const;
    std::vector<const Exam*> examsOfCourse(const std::string& courseCode) const;
    std::vector<const Exam*> examsOfStudent(const std::string& studentId) const;
    std::vector<std::string> studentsOfExam(const std::string& examId) const;
    std::string examLabel(const std::string& examId) const;   // "EX-CS201  CS201 Data Structures"
    std::string courseTitle(const std::string& courseCode) const;

    // ---- conflict graph ----
    ConflictGraph buildConflictGraph() const;                                   // every exam, every student
    ConflictGraph buildConflictGraphFor(const std::set<std::string>& studentIds) const; // e.g. our group

    // ---- main timetable ----
    Timetable& timetable() noexcept { return timetable_; }
    const Timetable& timetable() const noexcept { return timetable_; }
    void applyColoring(const ConflictGraph& graph, const ColoringResult& result);
    TimetableStatus timetableStatus() const;
    std::vector<std::string> examsBlockingSlot(const std::string& examId, int slot) const;
    OpResult moveExam(const std::string& examId, int slot);

    // ---- group (personal component) ----
    std::vector<const Student*> groupMembers() const;
    std::set<std::string> groupMemberIds() const;
    OpResult setGroupMembers(const std::vector<std::string>& studentIds);
    Timetable& groupTimetable() noexcept { return groupTimetable_; }
    const Timetable& groupTimetable() const noexcept { return groupTimetable_; }

    // ---- bulk operations used by DataStore / SeedData ----
    void clearAll();
    Repository<Student>& mutableStudents() noexcept { return students_; }
    Repository<Course>& mutableCourses() noexcept { return courses_; }
    Repository<Exam>& mutableExams() noexcept { return exams_; }
    RegistrationBook& mutableRegistrations() noexcept { return registrations_; }

    static constexpr std::size_t kGroupSize = 3;

private:
    ConflictGraph buildGraph(const std::set<std::string>* studentFilter) const;
    void forgetExamInTimetables(const std::string& examId);

    Repository<Student> students_;
    Repository<Course> courses_;
    Repository<Exam> exams_;
    RegistrationBook registrations_;
    Timetable timetable_;
    Timetable groupTimetable_;
};
