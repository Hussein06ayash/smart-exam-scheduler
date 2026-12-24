#pragma once
// ---------------------------------------------------------------------------
// Json - a small, self-contained JSON reader/writer (no external libraries).
//
//  * JsonValue holds null / bool / number / string / array / object.
//  * Objects keep their keys in insertion order, so the files we write are
//    stable and easy to read in Notepad during the demo.
//  * JsonValue::parse() reports errors with line and column numbers
//    (e.g. "line 12, column 5: trailing comma before ']'").
//  * dump() pretty-prints with 2-space indentation.
// ---------------------------------------------------------------------------
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

class JsonError : public std::runtime_error {
public:
    explicit JsonError(const std::string& message);
};

class JsonParseError : public JsonError {
public:
    JsonParseError(const std::string& message, int line, int column);
    int line() const noexcept;
    int column() const noexcept;

private:
    int line_;
    int column_;
};

class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    JsonValue() = default;
    JsonValue(std::nullptr_t);
    JsonValue(bool value);
    JsonValue(int value);
    JsonValue(double value);
    JsonValue(const char* value);
    JsonValue(std::string value);

    static JsonValue makeArray();
    static JsonValue makeObject();

    Type type() const noexcept;
    bool isNull() const noexcept;
    bool isBool() const noexcept;
    bool isNumber() const noexcept;
    bool isString() const noexcept;
    bool isArray() const noexcept;
    bool isObject() const noexcept;
    static const char* typeName(Type type) noexcept;

    bool asBool() const;
    double asNumber() const;
    int asInt() const;                 // must be a whole number in int range
    const std::string& asString() const;

    // ---- arrays (size() also works for objects) ----
    std::size_t size() const noexcept;
    const JsonValue& at(std::size_t index) const;
    void push(JsonValue value);
    const std::vector<JsonValue>& elements() const;

    // ---- objects ----
    bool has(const std::string& key) const;
    const JsonValue& get(const std::string& key) const;   // throws if missing
    void set(const std::string& key, JsonValue value);    // insert or replace
    const std::vector<std::string>& keys() const;

    // Convenience getters with fallbacks (wrong type -> JsonError).
    std::string getString(const std::string& key, const std::string& fallback = "") const;
    int getInt(const std::string& key, int fallback) const;
    bool getBool(const std::string& key, bool fallback) const;

    std::string dump(int indent = 2) const;
    static JsonValue parse(const std::string& text);

private:
    void requireType(Type expected, const char* operation) const;
    void dumpTo(std::string& out, int indent, int depth) const;
    std::ptrdiff_t findKey(const std::string& key) const;

    Type type_ = Type::Null;
    bool bool_ = false;
    double number_ = 0.0;
    std::string string_;
    std::vector<std::string> keys_;   // object keys, parallel to items_
    std::vector<JsonValue> items_;    // array elements, or object values
};
