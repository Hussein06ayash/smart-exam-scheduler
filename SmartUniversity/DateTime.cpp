#include "DateTime.h"

#include "TextUtils.h"

#include <chrono>
#include <stdexcept>

namespace {

const char* const kWeekdays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
const char* const kMonths[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                               "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

bool isLeap(int y) noexcept {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

int daysInMonth(int y, int m) noexcept {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && isLeap(y)) {
        return 29;
    }
    return days[m - 1];
}

std::string twoDigits(int v) {
    return (v < 10 ? "0" : "") + std::to_string(v);
}

bool allDigits(const std::string& s) {
    if (s.empty()) {
        return false;
    }
    for (char c : s) {
        if (c < '0' || c > '9') {
            return false;
        }
    }
    return true;
}

} // namespace

Date::Date(int year, int month, int day) : year_(year), month_(month), day_(day) {
    if (!isValid(year, month, day)) {
        throw std::invalid_argument("invalid date");
    }
}

bool Date::isValid(int year, int month, int day) noexcept {
    if (year < 1900 || year > 2200 || month < 1 || month > 12 || day < 1) {
        return false;
    }
    return day <= daysInMonth(year, month);
}

bool Date::tryParse(const std::string& text, Date& out) {
    const std::string t = text::trim(text);
    if (t.size() != 10 || t[4] != '-' || t[7] != '-') {
        return false;
    }
    const std::string ys = t.substr(0, 4);
    const std::string ms = t.substr(5, 2);
    const std::string ds = t.substr(8, 2);
    if (!allDigits(ys) || !allDigits(ms) || !allDigits(ds)) {
        return false;
    }
    const int y = std::stoi(ys);
    const int m = std::stoi(ms);
    const int d = std::stoi(ds);
    if (!isValid(y, m, d)) {
        return false;
    }
    out = Date(y, m, d);
    return true;
}

// Howard Hinnant's days_from_civil algorithm.
long long Date::dayNumber() const noexcept {
    const long long y = static_cast<long long>(year_) - (month_ <= 2 ? 1 : 0);
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const long long yoe = y - era * 400;
    const long long mp = (month_ + 9) % 12; // March = 0
    const long long doy = (153 * mp + 2) / 5 + day_ - 1;
    const long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

// Inverse: civil_from_days.
Date Date::fromDayNumber(long long days) {
    days += 719468;
    const long long era = (days >= 0 ? days : days - 146096) / 146097;
    const long long doe = days - era * 146097;
    const long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const long long mp = (5 * doy + 2) / 153;
    const long long d = doy - (153 * mp + 2) / 5 + 1;
    const long long m = mp < 10 ? mp + 3 : mp - 9;
    const long long y = yoe + era * 400 + (m <= 2 ? 1 : 0);
    Date result;
    result.year_ = static_cast<int>(y);
    result.month_ = static_cast<int>(m);
    result.day_ = static_cast<int>(d);
    return result;
}

Date Date::todayUtc() {
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    const long long seconds = std::chrono::duration_cast<std::chrono::seconds>(now).count();
    long long days = seconds / 86400;
    if (seconds % 86400 < 0) {
        --days;
    }
    return fromDayNumber(days);
}

Date Date::plusDays(long long days) const {
    return fromDayNumber(dayNumber() + days);
}

int Date::weekday() const noexcept {
    const long long z = dayNumber();
    // 1970-01-01 was a Thursday (4).
    const long long w = (z >= -4) ? (z + 4) % 7 : (z + 5) % 7 + 6;
    return static_cast<int>(w);
}

std::string Date::iso() const {
    return std::to_string(year_) + "-" + twoDigits(month_) + "-" + twoDigits(day_);
}

std::string Date::pretty() const {
    return std::string(kWeekdays[weekday()]) + " " + twoDigits(day_) + " " + kMonths[month_ - 1];
}

std::string Date::prettyWithYear() const {
    return pretty() + " " + std::to_string(year_);
}

namespace timeutil {

bool tryParseClock(const std::string& text, int& minutes) {
    const std::string t = text::trim(text);
    const std::size_t colon = t.find(':');
    if (colon == std::string::npos || colon == 0 || colon > 2 || t.size() - colon != 3) {
        return false;
    }
    const std::string hs = t.substr(0, colon);
    const std::string ms = t.substr(colon + 1);
    if (!allDigits(hs) || !allDigits(ms)) {
        return false;
    }
    const int h = std::stoi(hs);
    const int m = std::stoi(ms);
    if (h > 23 || m > 59) {
        return false;
    }
    minutes = h * 60 + m;
    return true;
}

std::string formatClock(int minutes) {
    if (minutes < 0) {
        return "--:--";
    }
    return twoDigits(minutes / 60) + ":" + twoDigits(minutes % 60);
}

std::string formatRange(int startMinutes, int endMinutes) {
    return formatClock(startMinutes) + "-" + formatClock(endMinutes);
}

const char* weekdayShortName(int weekday) {
    if (weekday < 0 || weekday > 6) {
        return "???";
    }
    return kWeekdays[weekday];
}

bool tryParseWeekday(const std::string& text, int& weekday) {
    const std::string t = text::toLower(text::trim(text));
    if (t.size() < 3) {
        return false;
    }
    for (int i = 0; i < 7; ++i) {
        if (t.compare(0, 3, text::toLower(kWeekdays[i])) == 0) {
            weekday = i;
            return true;
        }
    }
    return false;
}

std::string utcTimestampNow() {
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    long long seconds = std::chrono::duration_cast<std::chrono::seconds>(now).count();
    long long days = seconds / 86400;
    long long rem = seconds % 86400;
    if (rem < 0) {
        rem += 86400;
        --days;
    }
    const Date d = Date::fromDayNumber(days);
    const int h = static_cast<int>(rem / 3600);
    const int m = static_cast<int>((rem % 3600) / 60);
    const int s = static_cast<int>(rem % 60);
    return d.iso() + "T" + twoDigits(h) + ":" + twoDigits(m) + ":" + twoDigits(s) + "Z";
}

} // namespace timeutil
