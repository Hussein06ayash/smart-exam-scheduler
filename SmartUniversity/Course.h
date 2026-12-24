#pragma once
// ---------------------------------------------------------------------------
// Course - a course offered by the university (e.g. CS201 Data Structures).
// Course codes are normalized ("cs 201" -> "CS201") so lookups never fail
// because of spacing or letter case.
// ---------------------------------------------------------------------------
#include "Entity.h"

#include <string>

class Course : public Entity {
public:
    Course() = default;
    Course(const std::string& code, const std::string& title, int credits, const std::string& department);

    const std::string& code() const noexcept { return code_; }
    const std::string& title() const noexcept { return title_; }
    int credits() const noexcept { return credits_; }
    const std::string& department() const noexcept { return department_; }

    void setTitle(const std::string& title);
    void setCredits(int credits);
    void setDepartment(const std::string& department);

    std::string label() const; // "CS201 Data Structures"

    std::string key() const override;
    JsonValue toJson() const override;
    std::string summary() const override;

    static Course fromJson(const JsonValue& json);

    static constexpr int kMaxCredits = 6;

private:
    std::string code_;
    std::string title_;
    int credits_ = 3;
    std::string department_;
};
