#include "Student.h"

#include "TextUtils.h"

#include <stdexcept>

Student::Student(const std::string& id, const std::string& name, const std::string& major, int year,
                 bool groupMember)
    : id_(text::normalizeId(id)), groupMember_(groupMember) {
    if (!text::isValidId(id_)) {
        throw std::invalid_argument("invalid student ID \"" + id + "\"");
    }
    setName(name);
    setMajor(major);
    setYear(year);
}

void Student::setName(const std::string& name) {
    if (!text::isValidPersonName(name)) {
        throw std::invalid_argument("invalid student name \"" + name + "\"");
    }
    name_ = text::trim(name);
}

void Student::setMajor(const std::string& major) {
    if (!text::isPrintableText(major, 40)) {
        throw std::invalid_argument("major must be 1-40 printable characters");
    }
    major_ = text::trim(major);
}

void Student::setYear(int year) {
    if (year < kMinYear || year > kMaxYear) {
        throw std::invalid_argument("year must be between 1 and 6");
    }
    year_ = year;
}

std::string Student::key() const {
    return id_;
}

JsonValue Student::toJson() const {
    JsonValue obj = JsonValue::makeObject();
    obj.set("id", id_);
    obj.set("name", name_);
    obj.set("major", major_);
    obj.set("year", year_);
    obj.set("groupMember", groupMember_);
    return obj;
}

std::string Student::summary() const {
    return id_ + "  " + name_ + "  (" + major_ + ", year " + std::to_string(year_) + ")" +
           (groupMember_ ? "  [group member]" : "");
}

Student Student::fromJson(const JsonValue& json) {
    if (!json.isObject()) {
        throw JsonError("each student must be a JSON object");
    }
    return Student(json.get("id").asString(), json.get("name").asString(), json.getString("major", "Undeclared"),
                   json.getInt("year", 1), json.getBool("groupMember", false));
}
