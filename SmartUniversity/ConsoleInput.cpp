#include "ConsoleInput.h"

#include "TextUtils.h"

#include <istream>
#include <ostream>

InputClosed::InputClosed() : std::runtime_error("input stream closed") {}

ConsoleInput::ConsoleInput(std::istream& in, std::ostream& out, bool echo) : in_(in), out_(out), echo_(echo) {}

std::string ConsoleInput::readLine(const std::string& prompt) {
    out_ << prompt << std::flush;
    std::string line;
    if (!std::getline(in_, line)) {
        out_ << "\n";
        throw InputClosed();
    }
    if (line.size() > 300) {
        line.resize(300); // guard against pasted walls of text
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back(); // Windows line endings in a redirected file
    }
    if (echo_) {
        out_ << line << "\n";
    }
    return text::trim(line);
}

int ConsoleInput::readMenuChoice(int min, int max) {
    for (;;) {
        const std::string line = readLine("\n  Choose an option: ");
        int value = 0;
        if (text::tryParseInt(line, value) && value >= min && value <= max) {
            return value;
        }
        out_ << "  ! Please type a number from " << min << " to " << max << ".\n";
    }
}

std::optional<int> ConsoleInput::readInt(const std::string& prompt, int min, int max, bool allowBlank) {
    for (;;) {
        const std::string line = readLine(prompt);
        if (line.empty() && allowBlank) {
            return std::nullopt;
        }
        int value = 0;
        if (text::tryParseInt(line, value) && value >= min && value <= max) {
            return value;
        }
        out_ << "  ! Enter a whole number between " << min << " and " << max
             << (allowBlank ? " (or press Enter to cancel)" : "") << ".\n";
    }
}

std::optional<std::string> ConsoleInput::readText(const std::string& prompt,
                                                  const std::function<bool(const std::string&)>& isValid,
                                                  const std::string& errorMessage, bool allowBlank) {
    for (;;) {
        const std::string line = readLine(prompt);
        if (line.empty() && allowBlank) {
            return std::nullopt;
        }
        if (!line.empty() && isValid(line)) {
            return line;
        }
        out_ << "  ! " << errorMessage << (allowBlank ? " (or press Enter to cancel)" : "") << "\n";
    }
}

bool ConsoleInput::confirm(const std::string& prompt) {
    for (;;) {
        const std::string answer = text::toLower(readLine(prompt + " (y/n): "));
        if (answer == "y" || answer == "yes") {
            return true;
        }
        if (answer == "n" || answer == "no") {
            return false;
        }
        out_ << "  ! Please answer y or n.\n";
    }
}

std::optional<Date> ConsoleInput::readDate(const std::string& prompt, bool allowBlank) {
    for (;;) {
        const std::string line = readLine(prompt);
        if (line.empty() && allowBlank) {
            return std::nullopt;
        }
        Date date;
        if (Date::tryParse(line, date)) {
            return date;
        }
        out_ << "  ! Use the format YYYY-MM-DD with a real calendar date, e.g. 2026-12-15.\n";
    }
}

std::optional<int> ConsoleInput::readClock(const std::string& prompt, bool allowBlank) {
    for (;;) {
        const std::string line = readLine(prompt);
        if (line.empty() && allowBlank) {
            return std::nullopt;
        }
        int minutes = 0;
        if (timeutil::tryParseClock(line, minutes)) {
            return minutes;
        }
        out_ << "  ! Use 24-hour time HH:MM, e.g. 09:00 or 14:30.\n";
    }
}

void ConsoleInput::pause() {
    readLine("\n  Press Enter to continue...");
}
