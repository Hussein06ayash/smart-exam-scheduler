#pragma once
// ---------------------------------------------------------------------------
// ConsoleInput - every keyboard read in the program goes through here.
//
//  * Reads whole lines with std::getline, so typing "abc" where a number is
//    expected never leaves std::cin in a failed state or loops forever.
//  * Re-asks until the value is valid (range, date format, time format...).
//  * A blank line means "cancel" wherever a prompt says so.
//  * If the input stream ends (Ctrl+Z / end of a test script), it throws
//    InputClosed so the app can save and exit cleanly.
// ---------------------------------------------------------------------------
#include "DateTime.h"

#include <functional>
#include <iosfwd>
#include <optional>
#include <stdexcept>
#include <string>

class InputClosed : public std::runtime_error {
public:
    InputClosed();
};

class ConsoleInput {
public:
    ConsoleInput(std::istream& in, std::ostream& out, bool echo);

    std::string readLine(const std::string& prompt);
    int readMenuChoice(int min, int max);
    std::optional<int> readInt(const std::string& prompt, int min, int max, bool allowBlank);
    std::optional<std::string> readText(const std::string& prompt,
                                        const std::function<bool(const std::string&)>& isValid,
                                        const std::string& errorMessage, bool allowBlank);
    bool confirm(const std::string& prompt);
    std::optional<Date> readDate(const std::string& prompt, bool allowBlank);
    std::optional<int> readClock(const std::string& prompt, bool allowBlank);
    void pause();

private:
    std::istream& in_;
    std::ostream& out_;
    bool echo_; // print what was typed (useful when input is piped from a test script)
};
