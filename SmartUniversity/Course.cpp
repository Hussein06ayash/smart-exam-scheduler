#include "Course.h"

#include "TextUtils.h"

#include <stdexcept>

Course::Course(const std::string& code, const std::string& title, int credits, const std::string& department)
    : code_(text::normalizeId(code)) {
    if (!text::isValidId(code_, 3, 12)) {
        throw std::invalid_argument("invalid course code \"" + code + "\" (use letters/digits, e.g. CS201)");
    }
    setTitle(title);
    setCredits(credits);
    setDepartment(department);
}

void Course::setTitle(const std::string& title) {
    if (!text::isPrintableText(title, 60)) {
        throw std::invalid_argument("course title must be 1-60 printable characters");
    }
    title_ = text::trim(title);
}

void Course::setCredits(int credits) {
    if (credits < 0 || credits > kMaxCredits) {
        throw std::invalid_argument("credits must be between 0 and 6");
    }
    credits_ = credits;
}

void Course::setDepartment(const std::string& department) {
    if (!text::isPrintableText(department, 40)) {
        throw std::invalid_argument("department must be 1-40 printable characters");
    }
    department_ = text::trim(department);
}

std::string Course::label() const {
    return code_ + " " + title_;
}

std::string Course::key() const {
    return code_;
}

JsonValue Course::toJson() const {
    JsonValue obj = JsonValue::makeObject();
    obj.set("code", code_);
    obj.set("title", title_);
    obj.set("credits", credits_);
    obj.set("department", department_);
    return obj;
}

std::string Course::summary() const {
    return code_ + "  " + title_ + "  (" + department_ + ", " + std::to_string(credits_) + " cr)";
}

Course Course::fromJson(const JsonValue& json) {
    if (!json.isObject()) {
        throw JsonError("each course must be a JSON object");
    }
    return Course(json.get("code").asString(), json.get("title").asString(), json.getInt("credits", 3),
                  json.getString("department", "General"));
}
