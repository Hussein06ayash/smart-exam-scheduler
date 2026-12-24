#pragma once
// ---------------------------------------------------------------------------
// Student - a registered student. Course registrations are NOT stored here;
// they live in RegistrationBook (registrations.json) so a student/course pair
// is recorded exactly once.
// ---------------------------------------------------------------------------
#include "Entity.h"

#include <string>

class Student : public Entity {
public:
    Student() = default;
    Student(const std::string& id, const std::string& name, const std::string& major, int year,
            bool groupMember = false);

    const std::string& id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
    const std::string& major() const noexcept { return major_; }
    int year() const noexcept { return year_; }
    bool isGroupMember() const noexcept { return groupMember_; }

    void setName(const std::string& name);
    void setMajor(const std::string& major);
    void setYear(int year);
    void setGroupMember(bool member) noexcept { groupMember_ = member; }

    std::string key() const override;
    JsonValue toJson() const override;
    std::string summary() const override;

    static Student fromJson(const JsonValue& json); // throws JsonError / std::invalid_argument

    static constexpr int kMinYear = 1;
    static constexpr int kMaxYear = 6;

private:
    std::string id_;
    std::string name_;
    std::string major_;
    int year_ = 1;
    bool groupMember_ = false;
};
