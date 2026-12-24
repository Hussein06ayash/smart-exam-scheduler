#pragma once
// ---------------------------------------------------------------------------
// Registration / RegistrationBook - the many-to-many link between students
// and courses (registrations.json).
//
// RegistrationBook keeps the master std::set of pairs plus two index maps
// (student -> courses, course -> students) so both directions are O(log n).
// These indexes are exactly what the conflict-graph builder needs.
// ---------------------------------------------------------------------------
#include "Json.h"

#include <map>
#include <set>
#include <string>
#include <vector>

class Registration {
public:
    Registration(const std::string& studentId, const std::string& courseCode);

    const std::string& studentId() const noexcept { return studentId_; }
    const std::string& courseCode() const noexcept { return courseCode_; }

    JsonValue toJson() const;
    static Registration fromJson(const JsonValue& json);

    friend bool operator<(const Registration& a, const Registration& b) {
        if (a.studentId_ != b.studentId_) {
            return a.studentId_ < b.studentId_;
        }
        return a.courseCode_ < b.courseCode_;
    }
    friend bool operator==(const Registration& a, const Registration& b) {
        return a.studentId_ == b.studentId_ && a.courseCode_ == b.courseCode_;
    }

private:
    std::string studentId_;
    std::string courseCode_;
};

class RegistrationBook {
public:
    bool add(const std::string& studentId, const std::string& courseCode);    // false if already there
    bool remove(const std::string& studentId, const std::string& courseCode); // false if absent
    bool contains(const std::string& studentId, const std::string& courseCode) const;

    std::vector<std::string> coursesOf(const std::string& studentId) const;  // sorted
    std::vector<std::string> studentsIn(const std::string& courseCode) const; // sorted
    std::size_t countForStudent(const std::string& studentId) const;
    std::size_t countForCourse(const std::string& courseCode) const;

    std::size_t removeStudent(const std::string& studentId); // returns how many were removed
    std::size_t removeCourse(const std::string& courseCode);

    std::size_t size() const noexcept { return all_.size(); }
    bool empty() const noexcept { return all_.empty(); }
    const std::set<Registration>& all() const noexcept { return all_; }
    void clear();

    JsonValue toJson() const;

private:
    std::set<Registration> all_;
    std::map<std::string, std::set<std::string>> byStudent_;
    std::map<std::string, std::set<std::string>> byCourse_;
};
