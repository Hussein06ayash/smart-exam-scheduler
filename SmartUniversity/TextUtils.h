#pragma once
// ---------------------------------------------------------------------------
// TextUtils - small string helpers shared by the whole project.
// Everything here is ASCII-safe so the console output looks the same in the
// Visual Studio debug console, Windows Terminal and Linux terminals.
// ---------------------------------------------------------------------------
#include <string>
#include <vector>

namespace text {

std::string trim(const std::string& s);
std::string toUpper(std::string s);
std::string toLower(std::string s);

// "csc 310 " -> "CSC310"  (IDs and course codes are stored this way)
std::string normalizeId(const std::string& raw);

bool containsIgnoreCase(const std::string& haystack, const std::string& needle);
bool equalsIgnoreCase(const std::string& a, const std::string& b);

// Letters/digits plus '-' and '_', between minLen and maxLen characters.
bool isValidId(const std::string& id, std::size_t minLen = 2, std::size_t maxLen = 16);

// Letters (including UTF-8 bytes), spaces, '.', '-', '\'' ; at least one letter.
bool isValidPersonName(const std::string& name);

// Printable text with no control characters, not empty after trimming.
bool isPrintableText(const std::string& s, std::size_t maxLen = 80);

std::string join(const std::vector<std::string>& parts, const std::string& sep);
std::vector<std::string> split(const std::string& s, char sep);

// Pads/truncates for fixed-width console tables ("..." marks truncation).
std::string fit(const std::string& s, std::size_t width);
std::string padRight(const std::string& s, std::size_t width);
std::string padLeft(const std::string& s, std::size_t width);
std::string repeat(char c, std::size_t count);

// Parses an optionally signed decimal integer; rejects junk like "12abc".
bool tryParseInt(const std::string& s, int& out);

std::string plural(std::size_t count, const std::string& singular, const std::string& pluralForm);

} // namespace text
