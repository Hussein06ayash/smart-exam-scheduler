#pragma once
// ---------------------------------------------------------------------------
// Exam - one examination for a course. An exam becomes a VERTEX in the
// conflict graph. Its students are everyone registered in its course.
//
// "official" is optional: the date/time the university actually published.
// We use it in the personal component to compare our generated timetable
// with the real one.
// ---------------------------------------------------------------------------
#include "DateTime.h"
#include "Entity.h"

#include <string>

enum class ExamType { Final, Midterm, Makeup };

std::string toString(ExamType type);
bool tryParseExamType(const std::string& text, ExamType& out);

struct OfficialSlot {
    Date date;
    int startMinutes = -1;
    int endMinutes = -1;

    bool overlaps(const OfficialSlot& other) const noexcept;
    std::string label() const; // "Tue 15 Dec 09:00-11:00"
};

class Exam : public Entity {
public:
    Exam() = default;
    Exam(const std::string& id, const std::string& courseCode, ExamType type, int durationMinutes);

    const std::string& id() const noexcept { return id_; }
    const std::string& courseCode() const noexcept { return courseCode_; }
    ExamType type() const noexcept { return type_; }
    int durationMinutes() const noexcept { return durationMinutes_; }

    bool hasOfficialSlot() const noexcept { return hasOfficial_; }
    const OfficialSlot& officialSlot() const noexcept { return official_; }

    void setCourseCode(const std::string& code);
    void setType(ExamType type) noexcept { type_ = type; }
    void setDurationMinutes(int minutes);
    void setOfficialSlot(const OfficialSlot& slot); // validates start < end
    void clearOfficialSlot() noexcept;

    std::string key() const override;
    JsonValue toJson() const override;
    std::string summary() const override;

    static Exam fromJson(const JsonValue& json);

    static constexpr int kMinDuration = 30;
    static constexpr int kMaxDuration = 300;

private:
    std::string id_;
    std::string courseCode_;
    ExamType type_ = ExamType::Final;
    int durationMinutes_ = 120;
    bool hasOfficial_ = false;
    OfficialSlot official_;
};
