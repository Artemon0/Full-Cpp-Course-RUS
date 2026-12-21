#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace cheat::json {

// Минимальный JSON-парсер без внешних зависимостей: нужен, чтобы читать
// offsets.json / client_dll.json, которые генерирует a2x/cs2-dumper.
class Value {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    Value() = default;

    Type type() const { return type_; }
    bool isNull() const { return type_ == Type::Null; }
    bool isBool() const { return type_ == Type::Bool; }
    bool isNumber() const { return type_ == Type::Number; }
    bool isString() const { return type_ == Type::String; }
    bool isArray() const { return type_ == Type::Array; }
    bool isObject() const { return type_ == Type::Object; }

    bool asBool(bool fallback = false) const { return isBool() ? boolValue_ : fallback; }
    double asNumber(double fallback = 0.0) const { return isNumber() ? numberValue_ : fallback; }
    std::int64_t asInt(std::int64_t fallback = 0) const {
        return isNumber() ? static_cast<std::int64_t>(numberValue_) : fallback;
    }
    const std::string &asString() const { return stringValue_; }
    const std::vector<Value> &asArray() const { return arrayValue_; }
    const std::map<std::string, Value> &asObject() const { return objectValue_; }

    // Поиск ключа в объекте. Возвращает nullptr, если ключа нет или это не объект.
    const Value *find(std::string_view key) const;

    static bool parse(std::string_view text, Value &out, std::string *error = nullptr);

private:
    friend class Parser;

    Type type_ = Type::Null;
    bool boolValue_ = false;
    double numberValue_ = 0.0;
    std::string stringValue_;
    std::vector<Value> arrayValue_;
    std::map<std::string, Value> objectValue_;
};

}  // namespace cheat::json
