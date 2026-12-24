#include "TextUtils.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <sstream>

namespace text {

namespace {
bool isSpace(char c) {
    return std::isspace(static_cast<unsigned char>(c)) != 0;
}
bool isAlpha(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) != 0;
}
bool isDigit(char c) {
    return std::isdigit(static_cast<unsigned char>(c)) != 0;
}
} // namespace

std::string trim(const std::string& s) {
    std::size_t first = 0;
    while (first < s.size() && isSpace(s[first])) {
        ++first;
    }
    std::size_t last = s.size();
    while (last > first && isSpace(s[last - 1])) {
        --last;
    }
    return s.substr(first, last - first);
}

std::string toUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](char c) {
        return static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    });
    return s;
}

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](char c) {
        return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    });
    return s;
}

std::string normalizeId(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (char c : raw) {
        if (!isSpace(c)) {
            out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
        }
    }
    return out;
}

bool containsIgnoreCase(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) {
        return true;
    }
    return toLower(haystack).find(toLower(needle)) != std::string::npos;
}

bool equalsIgnoreCase(const std::string& a, const std::string& b) {
    return toLower(a) == toLower(b);
}

bool isValidId(const std::string& id, std::size_t minLen, std::size_t maxLen) {
    if (id.size() < minLen || id.size() > maxLen) {
        return false;
    }
    return std::all_of(id.begin(), id.end(), [](char c) {
        return isAlpha(c) || isDigit(c) || c == '-' || c == '_';
    });
}

bool isValidPersonName(const std::string& name) {
    const std::string t = trim(name);
    if (t.empty() || t.size() > 60) {
        return false;
    }
    bool hasLetter = false;
    for (char c : t) {
        const auto uc = static_cast<unsigned char>(c);
        if (isAlpha(c) || uc >= 0x80) { // UTF-8 bytes allow non-English names
            hasLetter = true;
        } else if (c != ' ' && c != '.' && c != '-' && c != '\'') {
            return false;
        }
    }
    return hasLetter;
}

bool isPrintableText(const std::string& s, std::size_t maxLen) {
    const std::string t = trim(s);
    if (t.empty() || t.size() > maxLen) {
        return false;
    }
    return std::none_of(t.begin(), t.end(), [](char c) {
        const auto uc = static_cast<unsigned char>(c);
        return uc < 0x20 || uc == 0x7F;
    });
}

std::string join(const std::vector<std::string>& parts, const std::string& sep) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) {
            out += sep;
        }
        out += parts[i];
    }
    return out;
}

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> parts;
    std::string current;
    std::istringstream stream(s);
    while (std::getline(stream, current, sep)) {
        parts.push_back(current);
    }
    return parts;
}

std::string fit(const std::string& s, std::size_t width) {
    if (s.size() <= width) {
        return s;
    }
    if (width <= 3) {
        return s.substr(0, width);
    }
    return s.substr(0, width - 3) + "...";
}

std::string padRight(const std::string& s, std::size_t width) {
    if (s.size() >= width) {
        return s;
    }
    return s + std::string(width - s.size(), ' ');
}

std::string padLeft(const std::string& s, std::size_t width) {
    if (s.size() >= width) {
        return s;
    }
    return std::string(width - s.size(), ' ') + s;
}

std::string repeat(char c, std::size_t count) {
    return std::string(count, c);
}

bool tryParseInt(const std::string& s, int& out) {
    const std::string t = trim(s);
    if (t.empty() || t.size() > 11) {
        return false;
    }
    std::size_t i = 0;
    bool negative = false;
    if (t[0] == '-' || t[0] == '+') {
        negative = (t[0] == '-');
        i = 1;
        if (t.size() == 1) {
            return false;
        }
    }
    long long value = 0;
    for (; i < t.size(); ++i) {
        if (!isDigit(t[i])) {
            return false;
        }
        value = value * 10 + (t[i] - '0');
    }
    if (negative) {
        value = -value;
    }
    if (value < INT_MIN || value > INT_MAX) {
        return false;
    }
    out = static_cast<int>(value);
    return true;
}

std::string plural(std::size_t count, const std::string& singular, const std::string& pluralForm) {
    return std::to_string(count) + " " + (count == 1 ? singular : pluralForm);
}

} // namespace text
