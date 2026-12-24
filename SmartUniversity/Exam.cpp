#include "Exam.h"

#include "TextUtils.h"

#include <stdexcept>

std::string toString(ExamType type) {
    switch (type) {
    case ExamType::Final: return "Final";
    case ExamType::Midterm: return "Midterm";
    case ExamType::Makeup: return "Makeup";
    }
    return "Final";
}

bool tryParseExamType(const std::string& text, ExamType& out) {
    const std::string t = text::toLower(text::trim(text));
    if (t == "final" || t == "f") {
        out = ExamType::Final;
    } else if (t == "midterm" || t == "mid" || t == "m") {
        out = ExamType::Midterm;
    } else if (t == "makeup" || t == "make-up" || t == "mk") {
        out = ExamType::Makeup;
    } else {
        return false;
    }
    return true;
}

bool OfficialSlot::overlaps(const OfficialSlot& other) const noexcept {
    return date == other.date && startMinutes < other.endMinutes && other.startMinutes < endMinutes;
}

std::string OfficialSlot::label() const {
    return date.pretty() + " " + timeutil::formatRange(startMinutes, endMinutes);
}

Exam::Exam(const std::string& id, const std::string& courseCode, ExamType type, int durationMinutes)
    : id_(text::normalizeId(id)), type_(type) {
    if (!text::isValidId(id_, 2, 20)) {
        throw std::invalid_argument("invalid exam ID \"" + id + "\"");
    }
    setCourseCode(courseCode);
    setDurationMinutes(durationMinutes);
}

void Exam::setCourseCode(const std::string& code) {
    const std::string normalized = text::normalizeId(code);
    if (!text::isValidId(normalized, 3, 12)) {
        throw std::invalid_argument("invalid course code \"" + code + "\"");
    }
    courseCode_ = normalized;
}

void Exam::setDurationMinutes(int minutes) {
    if (minutes < kMinDuration || minutes > kMaxDuration) {
        throw std::invalid_argument("duration must be between 30 and 300 minutes");
    }
    durationMinutes_ = minutes;
}

void Exam::setOfficialSlot(const OfficialSlot& slot) {
    if (slot.startMinutes < 0 || slot.endMinutes <= slot.startMinutes || slot.endMinutes > 24 * 60) {
        throw std::invalid_argument("official exam end time must be after its start time");
    }
    official_ = slot;
    hasOfficial_ = true;
}

void Exam::clearOfficialSlot() noexcept {
    hasOfficial_ = false;
    official_ = OfficialSlot{};
}

std::string Exam::key() const {
    return id_;
}

JsonValue Exam::toJson() const {
    JsonValue obj = JsonValue::makeObject();
    obj.set("id", id_);
    obj.set("courseCode", courseCode_);
    obj.set("type", toString(type_));
    obj.set("durationMinutes", durationMinutes_);
    if (hasOfficial_) {
        JsonValue off = JsonValue::makeObject();
        off.set("date", official_.date.iso());
        off.set("start", timeutil::formatClock(official_.startMinutes));
        off.set("end", timeutil::formatClock(official_.endMinutes));
        obj.set("official", off);
    } else {
        obj.set("official", nullptr);
    }
    return obj;
}

std::string Exam::summary() const {
    std::string s = id_ + "  " + courseCode_ + "  " + toString(type_) + ", " + std::to_string(durationMinutes_) + " min";
    if (hasOfficial_) {
        s += "  (official: " + official_.label() + ")";
    }
    return s;
}

Exam Exam::fromJson(const JsonValue& json) {
    if (!json.isObject()) {
        throw JsonError("each exam must be a JSON object");
    }
    ExamType type = ExamType::Final;
    const std::string typeText = json.getString("type", "Final");
    if (!tryParseExamType(typeText, type)) {
        throw JsonError("unknown exam type \"" + typeText + "\"");
    }
    Exam exam(json.get("id").asString(), json.get("courseCode").asString(), type, json.getInt("durationMinutes", 120));
    if (json.has("official") && json.get("official").isObject()) {
        const JsonValue& off = json.get("official");
        OfficialSlot slot;
        if (!Date::tryParse(off.getString("date"), slot.date) ||
            !timeutil::tryParseClock(off.getString("start"), slot.startMinutes) ||
            !timeutil::tryParseClock(off.getString("end"), slot.endMinutes)) {
            throw JsonError("exam " + exam.id() + ": official date must be YYYY-MM-DD and times HH:MM");
        }
        exam.setOfficialSlot(slot);
    }
    return exam;
}
