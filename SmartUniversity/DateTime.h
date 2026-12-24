#pragma once
// ---------------------------------------------------------------------------
// DateTime - calendar dates and clock times without <ctime> pitfalls.
// Dates are converted to a "day number" (days since 1970-01-01) using the
// well-known civil-calendar algorithm, so adding days and finding weekdays
// is exact and identical on every compiler.
// ---------------------------------------------------------------------------
#include <string>

class Date {
public:
    Date() = default;
    Date(int year, int month, int day); // throws std::invalid_argument if invalid

    static bool isValid(int year, int month, int day) noexcept;
    static bool tryParse(const std::string& text, Date& out); // strict "YYYY-MM-DD"
    static Date fromDayNumber(long long days);
    static Date todayUtc();

    int year() const noexcept { return year_; }
    int month() const noexcept { return month_; }
    int day() const noexcept { return day_; }

    long long dayNumber() const noexcept;
    Date plusDays(long long days) const;
    int weekday() const noexcept;            // 0 = Sunday ... 6 = Saturday
    std::string iso() const;                 // 2026-12-14
    std::string pretty() const;              // Mon 14 Dec
    std::string prettyWithYear() const;      // Mon 14 Dec 2026

    friend bool operator==(const Date& a, const Date& b) noexcept { return a.dayNumber() == b.dayNumber(); }
    friend bool operator!=(const Date& a, const Date& b) noexcept { return !(a == b); }
    friend bool operator<(const Date& a, const Date& b) noexcept { return a.dayNumber() < b.dayNumber(); }

private:
    int year_ = 1970;
    int month_ = 1;
    int day_ = 1;
};

namespace timeutil {

// "8:30" or "08:30" -> 510 minutes after midnight.
bool tryParseClock(const std::string& text, int& minutes);
std::string formatClock(int minutes);                 // 510 -> "08:30"
std::string formatRange(int startMinutes, int endMinutes); // "08:30-10:30"

const char* weekdayShortName(int weekday);            // 0 -> "Sun"
bool tryParseWeekday(const std::string& text, int& weekday); // "mon", "Monday" -> 1

std::string utcTimestampNow();                        // 2026-12-02T09:15:00Z

} // namespace timeutil
