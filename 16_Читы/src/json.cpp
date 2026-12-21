#include "json.h"

#include <cmath>
#include <cstdlib>
#include <string>

namespace cheat::json {

namespace {

constexpr int kMaxDepth = 128;

}  // namespace

const Value *Value::find(std::string_view key) const {
    if (!isObject()) {
        return nullptr;
    }
    const auto it = objectValue_.find(std::string(key));
    return it == objectValue_.end() ? nullptr : &it->second;
}

class Parser {
public:
    Parser(std::string_view text, std::string *error)
        : text_(text), error_(error) {}

    bool parseDocument(Value &out) {
        skipWhitespace();
        if (!parseValue(out, 0)) {
            return false;
        }
        skipWhitespace();
        if (pos_ != text_.size()) {
            return fail("лишние данные после JSON-документа");
        }
        return true;
    }

private:
    bool fail(const std::string &message) {
        if (error_) {
            *error_ = message + " (позиция " + std::to_string(pos_) + ")";
        }
        return false;
    }

    void skipWhitespace() {
        while (pos_ < text_.size()) {
            const char c = text_[pos_];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                ++pos_;
            } else {
                break;
            }
        }
    }

    bool consume(char expected) {
        if (pos_ < text_.size() && text_[pos_] == expected) {
            ++pos_;
            return true;
        }
        return false;
    }

    bool parseValue(Value &out, int depth) {
        if (depth > kMaxDepth) {
            return fail("слишком большая вложенность JSON");
        }
        skipWhitespace();
        if (pos_ >= text_.size()) {
            return fail("неожиданный конец JSON");
        }

        const char c = text_[pos_];
        if (c == '{') return parseObject(out, depth);
        if (c == '[') return parseArray(out, depth);
        if (c == '"') {
            out.type_ = Value::Type::String;
            return parseString(out.stringValue_);
        }
        if (c == 't') return parseLiteral("true", Value::Type::Bool, true, out);
        if (c == 'f') return parseLiteral("false", Value::Type::Bool, false, out);
        if (c == 'n') return parseLiteral("null", Value::Type::Null, false, out);
        if (c == '-' || (c >= '0' && c <= '9')) return parseNumber(out);
        return fail("неожиданный символ в JSON");
    }

    bool parseLiteral(std::string_view literal, Value::Type type, bool boolValue, Value &out) {
        if (text_.substr(pos_, literal.size()) != literal) {
            return fail("некорректный литерал JSON");
        }
        pos_ += literal.size();
        out.type_ = type;
        out.boolValue_ = boolValue;
        return true;
    }

    bool parseNumber(Value &out) {
        const std::size_t start = pos_;
        if (consume('-')) {}
        while (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9') {
            ++pos_;
        }
        if (pos_ < text_.size() && text_[pos_] == '.') {
            ++pos_;
            while (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9') {
                ++pos_;
            }
        }
        if (pos_ < text_.size() && (text_[pos_] == 'e' || text_[pos_] == 'E')) {
            ++pos_;
            if (pos_ < text_.size() && (text_[pos_] == '+' || text_[pos_] == '-')) {
                ++pos_;
            }
            while (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9') {
                ++pos_;
            }
        }

        const std::string token(text_.substr(start, pos_ - start));
        if (token.empty() || token == "-") {
            return fail("некорректное число JSON");
        }
        char *end = nullptr;
        const double value = std::strtod(token.c_str(), &end);
        if (!end || *end != '\0' || !std::isfinite(value)) {
            return fail("некорректное число JSON");
        }
        out.type_ = Value::Type::Number;
        out.numberValue_ = value;
        return true;
    }

    static void appendUtf8(std::string &out, std::uint32_t cp) {
        if (cp <= 0x7F) {
            out.push_back(static_cast<char>(cp));
        } else if (cp <= 0x7FF) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp <= 0xFFFF) {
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

    bool parseHex4(std::uint32_t &value) {
        if (pos_ + 4 > text_.size()) {
            return fail("оборванный \\u-escape");
        }
        value = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = text_[pos_++];
            value <<= 4;
            if (c >= '0' && c <= '9') value |= static_cast<std::uint32_t>(c - '0');
            else if (c >= 'a' && c <= 'f') value |= static_cast<std::uint32_t>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') value |= static_cast<std::uint32_t>(c - 'A' + 10);
            else return fail("некорректный \\u-escape");
        }
        return true;
    }

    bool parseString(std::string &out) {
        if (!consume('"')) {
            return fail("ожидалась строка");
        }
        out.clear();
        while (pos_ < text_.size()) {
            const unsigned char c = static_cast<unsigned char>(text_[pos_++]);
            if (c == '"') {
                return true;
            }
            if (c == '\\') {
                if (pos_ >= text_.size()) {
                    return fail("оборванный escape в строке");
                }
                const char esc = text_[pos_++];
                switch (esc) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u': {
                        std::uint32_t cp = 0;
                        if (!parseHex4(cp)) return false;
                        if (cp >= 0xD800 && cp <= 0xDBFF && pos_ + 2 <= text_.size() &&
                            text_[pos_] == '\\' && text_[pos_ + 1] == 'u') {
                            pos_ += 2;
                            std::uint32_t low = 0;
                            if (!parseHex4(low)) return false;
                            if (low >= 0xDC00 && low <= 0xDFFF) {
                                cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                            }
                        }
                        appendUtf8(out, cp);
                        break;
                    }
                    default:
                        return fail("неизвестный escape в строке");
                }
            } else if (c < 0x20) {
                return fail("управляющий символ в строке");
            } else {
                out.push_back(static_cast<char>(c));
            }
        }
        return fail("незакрытая строка");
    }

    bool parseArray(Value &out, int depth) {
        consume('[');
        out.type_ = Value::Type::Array;
        out.arrayValue_.clear();
        skipWhitespace();
        if (consume(']')) {
            return true;
        }
        while (true) {
            Value item;
            if (!parseValue(item, depth + 1)) {
                return false;
            }
            out.arrayValue_.push_back(std::move(item));
            skipWhitespace();
            if (consume(',')) {
                continue;
            }
            if (consume(']')) {
                return true;
            }
            return fail("ожидалась ',' или ']' в массиве");
        }
    }

    bool parseObject(Value &out, int depth) {
        consume('{');
        out.type_ = Value::Type::Object;
        out.objectValue_.clear();
        skipWhitespace();
        if (consume('}')) {
            return true;
        }
        while (true) {
            skipWhitespace();
            std::string key;
            if (!parseString(key)) {
                return false;
            }
            skipWhitespace();
            if (!consume(':')) {
                return fail("ожидалось ':' после ключа");
            }
            Value value;
            if (!parseValue(value, depth + 1)) {
                return false;
            }
            out.objectValue_[std::move(key)] = std::move(value);
            skipWhitespace();
            if (consume(',')) {
                continue;
            }
            if (consume('}')) {
                return true;
            }
            return fail("ожидалась ',' или '}' в объекте");
        }
    }

    std::string_view text_;
    std::string *error_ = nullptr;
    std::size_t pos_ = 0;
};

bool Value::parse(std::string_view text, Value &out, std::string *error) {
    out = Value{};
    Parser parser(text, error);
    return parser.parseDocument(out);
}

}  // namespace cheat::json
