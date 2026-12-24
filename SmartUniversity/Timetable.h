#pragma once
// ---------------------------------------------------------------------------
// Timetable - the result of coloring: exam ID -> slot number.
//
// TimetableConfig turns an abstract slot number (a graph color) into a real
// date and time: slots fill the periods of a day (e.g. 08:30, 11:30, 14:30)
// and then move to the next allowed day, skipping excluded weekdays.
// Slot numbers are 0-based in memory and shown/saved 1-based.
// ---------------------------------------------------------------------------
#include "DateTime.h"
#include "Json.h"

#include <map>
#include <set>
#include <string>
#include <vector>

struct Period {
    int startMinutes = 0;
    int endMinutes = 0;

    int lengthMinutes() const noexcept { return endMinutes - startMinutes; }
    std::string label() const; // "08:30-10:30"
};

struct SlotInfo {
    int slot = 0;       // 0-based color
    int dayIndex = 0;   // 0-based exam day
    Date date;
    Period period;

    std::string label() const;      // "Mon 14 Dec 08:30-10:30"
    std::string shortLabel() const; // "S3 Mon 14 Dec 08:30"
};

class TimetableConfig {
public:
    TimetableConfig();

    const Date& startDate() const noexcept { return startDate_; }
    const std::vector<Period>& periods() const noexcept { return periods_; }
    const std::set<int>& excludedWeekdays() const noexcept { return excludedWeekdays_; }
    int maxExamsPerSlot() const noexcept { return maxExamsPerSlot_; }
    int periodsPerDay() const noexcept { return static_cast<int>(periods_.size()); }

    void setStartDate(const Date& date) { startDate_ = date; }
    bool setPeriods(const std::vector<Period>& periods, std::string& error);
    bool setExcludedWeekdays(const std::set<int>& weekdays, std::string& error);
    void setMaxExamsPerSlot(int maxExams); // 0 = unlimited

    SlotInfo slotInfo(int slot) const;
    Date examDay(int dayIndex) const;      // n-th allowed day from the start date
    int shortestPeriodMinutes() const;
    std::string excludedDaysLabel() const; // "Sat, Sun"
    std::vector<int> excludedMondayFirst() const;

    JsonValue toJson() const;
    static TimetableConfig fromJson(const JsonValue& json, std::vector<std::string>& warnings);

private:
    Date startDate_;
    std::vector<Period> periods_;
    std::set<int> excludedWeekdays_;
    int maxExamsPerSlot_ = 0;
};

class Timetable {
public:
    TimetableConfig& config() noexcept { return config_; }
    const TimetableConfig& config() const noexcept { return config_; }

    bool empty() const noexcept { return slotOf_.empty(); }
    void clearAssignments();
    void assign(const std::string& examId, int slot);
    bool unassign(const std::string& examId);
    bool isScheduled(const std::string& examId) const;
    int slotOf(const std::string& examId) const; // -1 if not scheduled

    const std::map<std::string, int>& assignments() const noexcept { return slotOf_; }
    std::map<int, std::vector<std::string>> examsBySlot() const;
    int slotsUsed() const;   // number of distinct slots that hold an exam
    int highestSlot() const; // largest slot index in use, -1 if empty
    int daysUsed() const;

    const std::string& strategy() const noexcept { return strategy_; }
    const std::string& generatedAt() const noexcept { return generatedAt_; }
    void setGeneratedBy(const std::string& strategy, const std::string& timestamp);
    void markEdited(); // a manual move happened after generation

private:
    TimetableConfig config_;
    std::map<std::string, int> slotOf_;
    std::string strategy_;
    std::string generatedAt_;
};
