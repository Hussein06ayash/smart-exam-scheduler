#include "Timetable.h"

#include "TextUtils.h"

#include <algorithm>
#include <stdexcept>

// ---------------------------------------------------------------------------
// Period / SlotInfo
// ---------------------------------------------------------------------------
std::string Period::label() const {
    return timeutil::formatRange(startMinutes, endMinutes);
}

std::string SlotInfo::label() const {
    return date.pretty() + " " + period.label();
}

std::string SlotInfo::shortLabel() const {
    return "S" + std::to_string(slot + 1) + " " + date.pretty() + " " + timeutil::formatClock(period.startMinutes);
}

// ---------------------------------------------------------------------------
// TimetableConfig
// ---------------------------------------------------------------------------
// Defaults follow LAU's Fall 2026 final-exam period: it starts on Wednesday 9 December and uses
// two-hour blocks at 12:30, 14:45 and 17:00 (the blocks in our own exam schedules).
TimetableConfig::TimetableConfig() : startDate_(2026, 12, 9), excludedWeekdays_{0, 6} {
    periods_ = {{12 * 60 + 30, 14 * 60 + 30}, {14 * 60 + 45, 16 * 60 + 45}, {17 * 60, 19 * 60}};
}

bool TimetableConfig::setPeriods(const std::vector<Period>& periods, std::string& error) {
    if (periods.empty() || periods.size() > 6) {
        error = "a day needs between 1 and 6 exam periods";
        return false;
    }
    std::vector<Period> sorted = periods;
    std::sort(sorted.begin(), sorted.end(),
              [](const Period& a, const Period& b) { return a.startMinutes < b.startMinutes; });
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        if (sorted[i].lengthMinutes() < 30) {
            error = "period " + sorted[i].label() + " is shorter than 30 minutes";
            return false;
        }
        if (i > 0 && sorted[i].startMinutes < sorted[i - 1].endMinutes) {
            error = "periods " + sorted[i - 1].label() + " and " + sorted[i].label() + " overlap";
            return false;
        }
    }
    periods_ = sorted;
    return true;
}

bool TimetableConfig::setExcludedWeekdays(const std::set<int>& weekdays, std::string& error) {
    for (int d : weekdays) {
        if (d < 0 || d > 6) {
            error = "weekday out of range";
            return false;
        }
    }
    if (weekdays.size() >= 7) {
        error = "at least one weekday must remain available for exams";
        return false;
    }
    excludedWeekdays_ = weekdays;
    return true;
}

void TimetableConfig::setMaxExamsPerSlot(int maxExams) {
    if (maxExams < 0 || maxExams > 100) {
        throw std::invalid_argument("max exams per slot must be 0 (unlimited) to 100");
    }
    maxExamsPerSlot_ = maxExams;
}

Date TimetableConfig::examDay(int dayIndex) const {
    Date d = startDate_;
    while (excludedWeekdays_.count(d.weekday()) > 0) {
        d = d.plusDays(1);
    }
    for (int i = 0; i < dayIndex; ++i) {
        d = d.plusDays(1);
        while (excludedWeekdays_.count(d.weekday()) > 0) {
            d = d.plusDays(1);
        }
    }
    return d;
}

SlotInfo TimetableConfig::slotInfo(int slot) const {
    SlotInfo info;
    const int perDay = periodsPerDay() > 0 ? periodsPerDay() : 1;
    info.slot = slot;
    info.dayIndex = slot / perDay;
    info.date = examDay(info.dayIndex);
    info.period = periods_[static_cast<std::size_t>(slot % perDay)];
    return info;
}

int TimetableConfig::shortestPeriodMinutes() const {
    int shortest = 24 * 60;
    for (const Period& p : periods_) {
        shortest = std::min(shortest, p.lengthMinutes());
    }
    return shortest;
}

std::vector<int> TimetableConfig::excludedMondayFirst() const {
    std::vector<int> days(excludedWeekdays_.begin(), excludedWeekdays_.end());
    std::sort(days.begin(), days.end(), [](int a, int b) { return (a + 6) % 7 < (b + 6) % 7; });
    return days;
}

std::string TimetableConfig::excludedDaysLabel() const {
    if (excludedWeekdays_.empty()) {
        return "none";
    }
    std::vector<std::string> names;
    for (int d : excludedMondayFirst()) {
        names.emplace_back(timeutil::weekdayShortName(d));
    }
    return text::join(names, ", ");
}

JsonValue TimetableConfig::toJson() const {
    JsonValue obj = JsonValue::makeObject();
    obj.set("startDate", startDate_.iso());
    JsonValue periods = JsonValue::makeArray();
    for (const Period& p : periods_) {
        JsonValue po = JsonValue::makeObject();
        po.set("start", timeutil::formatClock(p.startMinutes));
        po.set("end", timeutil::formatClock(p.endMinutes));
        periods.push(po);
    }
    obj.set("periods", periods);
    JsonValue excluded = JsonValue::makeArray();
    for (int d : excludedMondayFirst()) {
        excluded.push(timeutil::weekdayShortName(d));
    }
    obj.set("excludedWeekdays", excluded);
    obj.set("maxExamsPerSlot", maxExamsPerSlot_);
    return obj;
}

TimetableConfig TimetableConfig::fromJson(const JsonValue& json, std::vector<std::string>& warnings) {
    TimetableConfig cfg;
    if (!json.isObject()) {
        warnings.push_back("timetable config missing - using defaults");
        return cfg;
    }
    Date start;
    if (Date::tryParse(json.getString("startDate"), start)) {
        cfg.startDate_ = start;
    } else {
        warnings.push_back("timetable startDate invalid - using default " + cfg.startDate_.iso());
    }
    if (json.has("periods") && json.get("periods").isArray()) {
        std::vector<Period> periods;
        for (const JsonValue& p : json.get("periods").elements()) {
            Period period;
            if (p.isObject() && timeutil::tryParseClock(p.getString("start"), period.startMinutes) &&
                timeutil::tryParseClock(p.getString("end"), period.endMinutes)) {
                periods.push_back(period);
            }
        }
        std::string error;
        if (!cfg.setPeriods(periods, error)) {
            warnings.push_back("timetable periods ignored (" + error + ")");
        }
    }
    if (json.has("excludedWeekdays") && json.get("excludedWeekdays").isArray()) {
        std::set<int> days;
        for (const JsonValue& d : json.get("excludedWeekdays").elements()) {
            int wd = 0;
            if (d.isString() && timeutil::tryParseWeekday(d.asString(), wd)) {
                days.insert(wd);
            }
        }
        std::string error;
        if (!cfg.setExcludedWeekdays(days, error)) {
            warnings.push_back("excludedWeekdays ignored (" + error + ")");
        }
    }
    const int maxPerSlot = json.getInt("maxExamsPerSlot", 0);
    if (maxPerSlot >= 0 && maxPerSlot <= 100) {
        cfg.maxExamsPerSlot_ = maxPerSlot;
    }
    return cfg;
}

// ---------------------------------------------------------------------------
// Timetable
// ---------------------------------------------------------------------------
void Timetable::clearAssignments() {
    slotOf_.clear();
    strategy_.clear();
    generatedAt_.clear();
}

void Timetable::assign(const std::string& examId, int slot) {
    if (slot < 0) {
        throw std::invalid_argument("slot must be non-negative");
    }
    slotOf_[examId] = slot;
}

bool Timetable::unassign(const std::string& examId) {
    return slotOf_.erase(examId) > 0;
}

bool Timetable::isScheduled(const std::string& examId) const {
    return slotOf_.count(examId) > 0;
}

int Timetable::slotOf(const std::string& examId) const {
    const auto it = slotOf_.find(examId);
    return it == slotOf_.end() ? -1 : it->second;
}

std::map<int, std::vector<std::string>> Timetable::examsBySlot() const {
    std::map<int, std::vector<std::string>> bySlot;
    for (const auto& entry : slotOf_) {
        bySlot[entry.second].push_back(entry.first);
    }
    return bySlot;
}

int Timetable::slotsUsed() const {
    return static_cast<int>(examsBySlot().size());
}

int Timetable::highestSlot() const {
    int highest = -1;
    for (const auto& entry : slotOf_) {
        highest = std::max(highest, entry.second);
    }
    return highest;
}

int Timetable::daysUsed() const {
    std::set<int> days;
    const int perDay = config_.periodsPerDay() > 0 ? config_.periodsPerDay() : 1;
    for (const auto& entry : slotOf_) {
        days.insert(entry.second / perDay);
    }
    return static_cast<int>(days.size());
}

void Timetable::setGeneratedBy(const std::string& strategy, const std::string& timestamp) {
    strategy_ = strategy;
    generatedAt_ = timestamp;
}

void Timetable::markEdited() {
    if (strategy_.find("(edited)") == std::string::npos) {
        strategy_ += strategy_.empty() ? "manual (edited)" : " (edited)";
    }
}
