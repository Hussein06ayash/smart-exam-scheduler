#include "Json.h"

#include <cmath>
#include <cstdlib>
#include <locale>
#include <sstream>
#include <utility>

// ===========================================================================
// Errors
// ===========================================================================
JsonError::JsonError(const std::string& message) : std::runtime_error(message) {}

JsonParseError::JsonParseError(const std::string& message, int line, int column)
    : JsonError("line " + std::to_string(line) + ", column " + std::to_string(column) + ": " + message),
      line_(line),
      column_(column) {}

int JsonParseError::line() const noexcept { return line_; }
int JsonParseError::column() const noexcept { return column_; }

// ===========================================================================
// Construction / type queries
// ===========================================================================
JsonValue::JsonValue(std::nullptr_t) {}
JsonValue::JsonValue(bool value) : type_(Type::Bool), bool_(value) {}
JsonValue::JsonValue(int value) : type_(Type::Number), number_(static_cast<double>(value)) {}
JsonValue::JsonValue(double value) : type_(Type::Number), number_(value) {}
JsonValue::JsonValue(const char* value) : type_(Type::String), string_(value != nullptr ? value : "") {}
JsonValue::JsonValue(std::string value) : type_(Type::String), string_(std::move(value)) {}

JsonValue JsonValue::makeArray() {
    JsonValue v;
    v.type_ = Type::Array;
    return v;
}

JsonValue JsonValue::makeObject() {
    JsonValue v;
    v.type_ = Type::Object;
    return v;
}

JsonValue::Type JsonValue::type() const noexcept { return type_; }
bool JsonValue::isNull() const noexcept { return type_ == Type::Null; }
bool JsonValue::isBool() const noexcept { return type_ == Type::Bool; }
bool JsonValue::isNumber() const noexcept { return type_ == Type::Number; }
bool JsonValue::isString() const noexcept { return type_ == Type::String; }
bool JsonValue::isArray() const noexcept { return type_ == Type::Array; }
bool JsonValue::isObject() const noexcept { return type_ == Type::Object; }

const char* JsonValue::typeName(Type type) noexcept {
    switch (type) {
    case Type::Null: return "null";
    case Type::Bool: return "boolean";
    case Type::Number: return "number";
    case Type::String: return "string";
    case Type::Array: return "array";
    case Type::Object: return "object";
    }
    return "unknown";
}

void JsonValue::requireType(Type expected, const char* operation) const {
    if (type_ != expected) {
        throw JsonError(std::string(operation) + ": expected " + typeName(expected) + " but found " +
                        typeName(type_));
    }
}

// ===========================================================================
// Accessors
// ===========================================================================
bool JsonValue::asBool() const {
    requireType(Type::Bool, "asBool");
    return bool_;
}

double JsonValue::asNumber() const {
    requireType(Type::Number, "asNumber");
    return number_;
}

int JsonValue::asInt() const {
    requireType(Type::Number, "asInt");
    if (std::floor(number_) != number_ || number_ < -2147483648.0 || number_ > 2147483647.0) {
        throw JsonError("asInt: number is not a whole number in int range");
    }
    return static_cast<int>(number_);
}

const std::string& JsonValue::asString() const {
    requireType(Type::String, "asString");
    return string_;
}

std::size_t JsonValue::size() const noexcept {
    return (type_ == Type::Array || type_ == Type::Object) ? items_.size() : 0;
}

const JsonValue& JsonValue::at(std::size_t index) const {
    requireType(Type::Array, "at");
    if (index >= items_.size()) {
        throw JsonError("at: index " + std::to_string(index) + " is out of range");
    }
    return items_[index];
}

void JsonValue::push(JsonValue value) {
    requireType(Type::Array, "push");
    items_.push_back(std::move(value));
}

const std::vector<JsonValue>& JsonValue::elements() const {
    requireType(Type::Array, "elements");
    return items_;
}

std::ptrdiff_t JsonValue::findKey(const std::string& key) const {
    for (std::size_t i = 0; i < keys_.size(); ++i) {
        if (keys_[i] == key) {
            return static_cast<std::ptrdiff_t>(i);
        }
    }
    return -1;
}

bool JsonValue::has(const std::string& key) const {
    return type_ == Type::Object && findKey(key) >= 0;
}

const JsonValue& JsonValue::get(const std::string& key) const {
    requireType(Type::Object, "get");
    const std::ptrdiff_t index = findKey(key);
    if (index < 0) {
        throw JsonError("missing field \"" + key + "\"");
    }
    return items_[static_cast<std::size_t>(index)];
}

void JsonValue::set(const std::string& key, JsonValue value) {
    requireType(Type::Object, "set");
    const std::ptrdiff_t index = findKey(key);
    if (index >= 0) {
        items_[static_cast<std::size_t>(index)] = std::move(value);
    } else {
        keys_.push_back(key);
        items_.push_back(std::move(value));
    }
}

const std::vector<std::string>& JsonValue::keys() const {
    requireType(Type::Object, "keys");
    return keys_;
}

std::string JsonValue::getString(const std::string& key, const std::string& fallback) const {
    if (!has(key) || get(key).isNull()) {
        return fallback;
    }
    const JsonValue& v = get(key);
    if (!v.isString()) {
        throw JsonError("field \"" + key + "\" should be a string");
    }
    return v.string_;
}

int JsonValue::getInt(const std::string& key, int fallback) const {
    if (!has(key) || get(key).isNull()) {
        return fallback;
    }
    try {
        return get(key).asInt();
    } catch (const JsonError&) {
        throw JsonError("field \"" + key + "\" should be a whole number");
    }
}

bool JsonValue::getBool(const std::string& key, bool fallback) const {
    if (!has(key) || get(key).isNull()) {
        return fallback;
    }
    const JsonValue& v = get(key);
    if (!v.isBool()) {
        throw JsonError("field \"" + key + "\" should be true or false");
    }
    return v.bool_;
}

// ===========================================================================
// Writer
// ===========================================================================
namespace {

void appendEscaped(std::string& out, const std::string& s) {
    static const char* hex = "0123456789abcdef";
    out.push_back('"');
    for (char c : s) {
        const auto uc = static_cast<unsigned char>(c);
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        default:
            if (uc < 0x20) {
                out += "\\u00";
                out.push_back(hex[(uc >> 4) & 0x0F]);
                out.push_back(hex[uc & 0x0F]);
            } else {
                out.push_back(c); // UTF-8 bytes are written as-is
            }
        }
    }
    out.push_back('"');
}

std::string formatNumber(double value) {
    if (!std::isfinite(value)) {
        return "null"; // JSON has no NaN/Infinity
    }
    if (std::floor(value) == value && std::fabs(value) < 1e15) {
        std::ostringstream oss;
        oss.imbue(std::locale::classic());
        oss << static_cast<long long>(value);
        return oss.str();
    }
    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss.precision(15);
    oss << value;
    return oss.str();
}

void newline(std::string& out, int indent, int depth) {
    if (indent > 0) {
        out.push_back('\n');
        out.append(static_cast<std::size_t>(indent) * static_cast<std::size_t>(depth), ' ');
    }
}

bool isScalar(const JsonValue& v) {
    return !v.isArray() && !v.isObject();
}

} // namespace

void JsonValue::dumpTo(std::string& out, int indent, int depth) const {
    switch (type_) {
    case Type::Null: out += "null"; break;
    case Type::Bool: out += bool_ ? "true" : "false"; break;
    case Type::Number: out += formatNumber(number_); break;
    case Type::String: appendEscaped(out, string_); break;
    case Type::Array: {
        if (items_.empty()) {
            out += "[]";
            break;
        }
        // Short arrays of plain values stay on one line: ["Sat", "Sun"]
        bool allScalar = true;
        std::size_t approxLength = 0;
        for (const JsonValue& item : items_) {
            allScalar = allScalar && isScalar(item);
            approxLength += item.string_.size() + 4;
        }
        if (allScalar && approxLength < 70) {
            out.push_back('[');
            for (std::size_t i = 0; i < items_.size(); ++i) {
                if (i > 0) {
                    out += ", ";
                }
                items_[i].dumpTo(out, 0, 0);
            }
            out.push_back(']');
            break;
        }
        out.push_back('[');
        for (std::size_t i = 0; i < items_.size(); ++i) {
            if (i > 0) {
                out.push_back(',');
            }
            newline(out, indent, depth + 1);
            items_[i].dumpTo(out, indent, depth + 1);
        }
        newline(out, indent, depth);
        out.push_back(']');
        break;
    }
    case Type::Object: {
        if (items_.empty()) {
            out += "{}";
            break;
        }
        // Short objects of plain values stay on one line too:
        // {"studentId": "S1001", "courseCode": "CS101"}
        bool flat = indent > 0;
        std::size_t width = 2;
        for (std::size_t i = 0; i < items_.size(); ++i) {
            flat = flat && isScalar(items_[i]);
            width += keys_[i].size() + items_[i].string_.size() + 10;
        }
        if (flat && width <= 72) {
            out.push_back('{');
            for (std::size_t i = 0; i < items_.size(); ++i) {
                if (i > 0) {
                    out += ", ";
                }
                appendEscaped(out, keys_[i]);
                out += ": ";
                items_[i].dumpTo(out, 0, 0);
            }
            out.push_back('}');
            break;
        }
        out.push_back('{');
        for (std::size_t i = 0; i < items_.size(); ++i) {
            if (i > 0) {
                out.push_back(',');
            }
            newline(out, indent, depth + 1);
            appendEscaped(out, keys_[i]);
            out += indent > 0 ? ": " : ":";
            items_[i].dumpTo(out, indent, depth + 1);
        }
        newline(out, indent, depth);
        out.push_back('}');
        break;
    }
    }
}

std::string JsonValue::dump(int indent) const {
    std::string out;
    dumpTo(out, indent < 0 ? 0 : indent, 0);
    if (indent > 0) {
        out.push_back('\n');
    }
    return out;
}

// ===========================================================================
// Parser (recursive descent)
// ===========================================================================
namespace {

class Parser {
public:
    explicit Parser(const std::string& text) : text_(text) {}

    JsonValue parseDocument() {
        // Notepad sometimes saves UTF-8 with a BOM - skip it quietly.
        if (text_.size() >= 3 && static_cast<unsigned char>(text_[0]) == 0xEF &&
            static_cast<unsigned char>(text_[1]) == 0xBB && static_cast<unsigned char>(text_[2]) == 0xBF) {
            pos_ = 3;
        }
        skipWhitespace();
        if (atEnd()) {
            fail("the file is empty (expected a JSON value)");
        }
        JsonValue value = parseValue(0);
        skipWhitespace();
        if (!atEnd()) {
            fail("unexpected text after the end of the JSON data");
        }
        return value;
    }

private:
    static constexpr int kMaxDepth = 200;

    [[noreturn]] void fail(const std::string& message) const {
        int line = 1;
        int column = 1;
        for (std::size_t i = 0; i < pos_ && i < text_.size(); ++i) {
            if (text_[i] == '\n') {
                ++line;
                column = 1;
            } else {
                ++column;
            }
        }
        throw JsonParseError(message, line, column);
    }

    bool atEnd() const { return pos_ >= text_.size(); }
    char peek() const { return atEnd() ? '\0' : text_[pos_]; }

    void skipWhitespace() {
        while (!atEnd()) {
            const char c = text_[pos_];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                ++pos_;
            } else {
                break;
            }
        }
    }

    void expect(char c, const char* context) {
        if (peek() != c) {
            fail(std::string("expected '") + c + "' " + context);
        }
        ++pos_;
    }

    JsonValue parseValue(int depth) {
        if (depth > kMaxDepth) {
            fail("data is nested too deeply");
        }
        skipWhitespace();
        const char c = peek();
        if (c == '{') {
            return parseObject(depth);
        }
        if (c == '[') {
            return parseArray(depth);
        }
        if (c == '"') {
            return JsonValue(parseString());
        }
        if (c == '-' || (c >= '0' && c <= '9')) {
            return JsonValue(parseNumber());
        }
        if (matchWord("true")) {
            return JsonValue(true);
        }
        if (matchWord("false")) {
            return JsonValue(false);
        }
        if (matchWord("null")) {
            return JsonValue(nullptr);
        }
        if (atEnd()) {
            fail("unexpected end of file (is a bracket or brace missing?)");
        }
        if (c == '\'') {
            fail("strings must use double quotes \"...\", not single quotes");
        }
        fail(std::string("unexpected character '") + c + "'");
    }

    bool matchWord(const char* word) {
        const std::string w(word);
        if (text_.compare(pos_, w.size(), w) == 0) {
            pos_ += w.size();
            return true;
        }
        return false;
    }

    JsonValue parseObject(int depth) {
        JsonValue obj = JsonValue::makeObject();
        ++pos_; // '{'
        skipWhitespace();
        if (peek() == '}') {
            ++pos_;
            return obj;
        }
        for (;;) {
            skipWhitespace();
            if (peek() == '}') {
                fail("trailing comma before '}' is not allowed in JSON");
            }
            if (peek() != '"') {
                fail("expected a field name in double quotes");
            }
            const std::string key = parseString();
            skipWhitespace();
            expect(':', "after a field name");
            JsonValue value = parseValue(depth + 1);
            obj.set(key, std::move(value));
            skipWhitespace();
            if (peek() == ',') {
                ++pos_;
                continue;
            }
            if (peek() == '}') {
                ++pos_;
                return obj;
            }
            if (atEnd()) {
                fail("unexpected end of file inside an object (missing '}'?)");
            }
            fail("expected ',' or '}' after a field value");
        }
    }

    JsonValue parseArray(int depth) {
        JsonValue arr = JsonValue::makeArray();
        ++pos_; // '['
        skipWhitespace();
        if (peek() == ']') {
            ++pos_;
            return arr;
        }
        for (;;) {
            skipWhitespace();
            if (peek() == ']') {
                fail("trailing comma before ']' is not allowed in JSON");
            }
            arr.push(parseValue(depth + 1));
            skipWhitespace();
            if (peek() == ',') {
                ++pos_;
                continue;
            }
            if (peek() == ']') {
                ++pos_;
                return arr;
            }
            if (atEnd()) {
                fail("unexpected end of file inside an array (missing ']'?)");
            }
            fail("expected ',' or ']' between array items");
        }
    }

    static void appendUtf8(std::string& out, unsigned long cp) {
        if (cp < 0x80) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }

    unsigned long parseHex4() {
        unsigned long value = 0;
        for (int i = 0; i < 4; ++i) {
            if (atEnd()) {
                fail("incomplete \\u escape");
            }
            const char c = text_[pos_++];
            value <<= 4;
            if (c >= '0' && c <= '9') {
                value |= static_cast<unsigned long>(c - '0');
            } else if (c >= 'a' && c <= 'f') {
                value |= static_cast<unsigned long>(c - 'a' + 10);
            } else if (c >= 'A' && c <= 'F') {
                value |= static_cast<unsigned long>(c - 'A' + 10);
            } else {
                fail("invalid hex digit in \\u escape");
            }
        }
        return value;
    }

    std::string parseString() {
        ++pos_; // opening quote
        std::string out;
        for (;;) {
            if (atEnd()) {
                fail("unterminated string (missing closing \")");
            }
            const char c = text_[pos_++];
            if (c == '"') {
                return out;
            }
            if (static_cast<unsigned char>(c) < 0x20) {
                --pos_;
                fail("line break or control character inside a string (use \\n)");
            }
            if (c != '\\') {
                out.push_back(c);
                continue;
            }
            if (atEnd()) {
                fail("unterminated escape sequence");
            }
            const char e = text_[pos_++];
            switch (e) {
            case '"': out.push_back('"'); break;
            case '\\': out.push_back('\\'); break;
            case '/': out.push_back('/'); break;
            case 'b': out.push_back('\b'); break;
            case 'f': out.push_back('\f'); break;
            case 'n': out.push_back('\n'); break;
            case 'r': out.push_back('\r'); break;
            case 't': out.push_back('\t'); break;
            case 'u': {
                unsigned long cp = parseHex4();
                if (cp >= 0xD800 && cp <= 0xDBFF) { // surrogate pair
                    if (text_.compare(pos_, 2, "\\u") != 0) {
                        fail("missing low surrogate in \\u escape");
                    }
                    pos_ += 2;
                    const unsigned long low = parseHex4();
                    if (low < 0xDC00 || low > 0xDFFF) {
                        fail("invalid low surrogate in \\u escape");
                    }
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                }
                appendUtf8(out, cp);
                break;
            }
            default:
                --pos_;
                fail(std::string("unknown escape sequence '\\") + e + "'");
            }
        }
    }

    double parseNumber() {
        const std::size_t start = pos_;
        if (peek() == '-') {
            ++pos_;
        }
        if (peek() == '0') {
            ++pos_;
        } else if (peek() >= '1' && peek() <= '9') {
            while (peek() >= '0' && peek() <= '9') {
                ++pos_;
            }
        } else {
            fail("invalid number");
        }
        if (peek() == '.') {
            ++pos_;
            if (!(peek() >= '0' && peek() <= '9')) {
                fail("digits expected after the decimal point");
            }
            while (peek() >= '0' && peek() <= '9') {
                ++pos_;
            }
        }
        if (peek() == 'e' || peek() == 'E') {
            ++pos_;
            if (peek() == '+' || peek() == '-') {
                ++pos_;
            }
            if (!(peek() >= '0' && peek() <= '9')) {
                fail("digits expected in the exponent");
            }
            while (peek() >= '0' && peek() <= '9') {
                ++pos_;
            }
        }
        // Parse with the classic "C" locale so '.' is always the decimal point.
        std::istringstream iss(text_.substr(start, pos_ - start));
        iss.imbue(std::locale::classic());
        double value = 0.0;
        iss >> value;
        if (iss.fail()) {
            pos_ = start;
            fail("number is out of range");
        }
        return value;
    }

    const std::string& text_;
    std::size_t pos_ = 0;
};

} // namespace

JsonValue JsonValue::parse(const std::string& text) {
    Parser parser(text);
    return parser.parseDocument();
}
