#include "Registration.h"

#include "TextUtils.h"

#include <stdexcept>

Registration::Registration(const std::string& studentId, const std::string& courseCode)
    : studentId_(text::normalizeId(studentId)), courseCode_(text::normalizeId(courseCode)) {
    if (studentId_.empty() || courseCode_.empty()) {
        throw std::invalid_argument("registration needs both a student ID and a course code");
    }
}

JsonValue Registration::toJson() const {
    JsonValue obj = JsonValue::makeObject();
    obj.set("studentId", studentId_);
    obj.set("courseCode", courseCode_);
    return obj;
}

Registration Registration::fromJson(const JsonValue& json) {
    if (!json.isObject()) {
        throw JsonError("each registration must be a JSON object");
    }
    return Registration(json.get("studentId").asString(), json.get("courseCode").asString());
}

bool RegistrationBook::add(const std::string& studentId, const std::string& courseCode) {
    const Registration reg(studentId, courseCode);
    if (!all_.insert(reg).second) {
        return false;
    }
    byStudent_[reg.studentId()].insert(reg.courseCode());
    byCourse_[reg.courseCode()].insert(reg.studentId());
    return true;
}

bool RegistrationBook::remove(const std::string& studentId, const std::string& courseCode) {
    const Registration reg(studentId, courseCode);
    if (all_.erase(reg) == 0) {
        return false;
    }
    auto s = byStudent_.find(reg.studentId());
    if (s != byStudent_.end()) {
        s->second.erase(reg.courseCode());
        if (s->second.empty()) {
            byStudent_.erase(s);
        }
    }
    auto c = byCourse_.find(reg.courseCode());
    if (c != byCourse_.end()) {
        c->second.erase(reg.studentId());
        if (c->second.empty()) {
            byCourse_.erase(c);
        }
    }
    return true;
}

bool RegistrationBook::contains(const std::string& studentId, const std::string& courseCode) const {
    return all_.count(Registration(studentId, courseCode)) > 0;
}

std::vector<std::string> RegistrationBook::coursesOf(const std::string& studentId) const {
    const auto it = byStudent_.find(text::normalizeId(studentId));
    if (it == byStudent_.end()) {
        return {};
    }
    return std::vector<std::string>(it->second.begin(), it->second.end());
}

std::vector<std::string> RegistrationBook::studentsIn(const std::string& courseCode) const {
    const auto it = byCourse_.find(text::normalizeId(courseCode));
    if (it == byCourse_.end()) {
        return {};
    }
    return std::vector<std::string>(it->second.begin(), it->second.end());
}

std::size_t RegistrationBook::countForStudent(const std::string& studentId) const {
    const auto it = byStudent_.find(text::normalizeId(studentId));
    return it == byStudent_.end() ? 0 : it->second.size();
}

std::size_t RegistrationBook::countForCourse(const std::string& courseCode) const {
    const auto it = byCourse_.find(text::normalizeId(courseCode));
    return it == byCourse_.end() ? 0 : it->second.size();
}

std::size_t RegistrationBook::removeStudent(const std::string& studentId) {
    std::size_t removed = 0;
    for (const std::string& course : coursesOf(studentId)) {
        if (remove(studentId, course)) {
            ++removed;
        }
    }
    return removed;
}

std::size_t RegistrationBook::removeCourse(const std::string& courseCode) {
    std::size_t removed = 0;
    for (const std::string& student : studentsIn(courseCode)) {
        if (remove(student, courseCode)) {
            ++removed;
        }
    }
    return removed;
}

void RegistrationBook::clear() {
    all_.clear();
    byStudent_.clear();
    byCourse_.clear();
}

JsonValue RegistrationBook::toJson() const {
    JsonValue arr = JsonValue::makeArray();
    for (const Registration& reg : all_) {
        arr.push(reg.toJson());
    }
    return arr;
}
