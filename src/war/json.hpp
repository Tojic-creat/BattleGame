#pragma once
#include "common.hpp"

namespace war {

// Small self-contained JSON reader/writer. It is intentionally limited to the
// JSON value types used by the original C# save format, so no third-party
// dependency is required.
// -----------------------------------------------------------------------------
struct Json {
    using Array = std::vector<Json>;
    using Object = std::map<std::string, Json>;
    std::variant<std::nullptr_t, bool, double, std::string, Array, Object> value{nullptr};

    Json() = default;
    Json(bool v) : value(v) {}
    Json(int v) : value(static_cast<double>(v)) {}
    Json(double v) : value(v) {}
    Json(std::string v) : value(std::move(v)) {}
    Json(const char* v) : value(std::string(v)) {}
    Json(Array v) : value(std::move(v)) {}
    Json(Object v) : value(std::move(v)) {}

    const Json* find(const std::string& key) const {
        const auto* obj = std::get_if<Object>(&value);
        if (!obj) return nullptr;
        auto it = obj->find(key);
        if (it != obj->end()) return &it->second;
        std::string wanted = key;
        std::transform(wanted.begin(), wanted.end(), wanted.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        for (const auto& [k, v] : *obj) {
            std::string current = k;
            std::transform(current.begin(), current.end(), current.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (current == wanted) return &v;
        }
        return nullptr;
    }
    std::string stringValue(const std::string& fallback = {}) const {
        if (const auto* p = std::get_if<std::string>(&value)) return *p;
        return fallback;
    }
    int intValue(int fallback = 0) const {
        if (const auto* p = std::get_if<double>(&value)) return static_cast<int>(*p);
        return fallback;
    }
    bool boolValue(bool fallback = false) const {
        if (const auto* p = std::get_if<bool>(&value)) return *p;
        return fallback;
    }
    const Array* arrayValue() const { return std::get_if<Array>(&value); }
    const Object* objectValue() const { return std::get_if<Object>(&value); }
};

class JsonParser {
public:
    explicit JsonParser(std::string text) : text_(std::move(text)) {}
    Json parse() {
        skipSpace();
        Json result = parseValue();
        skipSpace();
        if (pos_ != text_.size()) throw std::runtime_error("Лишние символы после JSON-документа");
        return result;
    }
private:
    std::string text_;
    std::size_t pos_{0};

    void skipSpace() {
        while (pos_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[pos_]))) ++pos_;
    }
    char peek() const { return pos_ < text_.size() ? text_[pos_] : '\0'; }
    bool consume(char c) {
        skipSpace();
        if (peek() != c) return false;
        ++pos_;
        return true;
    }
    void expect(char c) {
        if (!consume(c)) throw std::runtime_error(std::string("Ожидался символ '") + c + "' в JSON");
    }
    static void appendUtf8(std::string& out, unsigned code) {
        if (code <= 0x7F) out.push_back(static_cast<char>(code));
        else if (code <= 0x7FF) {
            out.push_back(static_cast<char>(0xC0 | (code >> 6)));
            out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xE0 | (code >> 12)));
            out.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
        }
    }
    std::string parseString() {
        expect('"');
        std::string out;
        while (pos_ < text_.size()) {
            char c = text_[pos_++];
            if (c == '"') return out;
            if (c != '\\') { out.push_back(c); continue; }
            if (pos_ >= text_.size()) break;
            char e = text_[pos_++];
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
                    if (pos_ + 4 > text_.size()) throw std::runtime_error("Некорректная Unicode-последовательность JSON");
                    unsigned code = 0;
                    for (int i = 0; i < 4; ++i) {
                        char h = text_[pos_++];
                        code <<= 4;
                        if (h >= '0' && h <= '9') code += h - '0';
                        else if (h >= 'a' && h <= 'f') code += 10 + h - 'a';
                        else if (h >= 'A' && h <= 'F') code += 10 + h - 'A';
                        else throw std::runtime_error("Некорректный Unicode-код в JSON");
                    }
                    appendUtf8(out, code);
                    break;
                }
                default: throw std::runtime_error("Некорректная escape-последовательность JSON");
            }
        }
        throw std::runtime_error("Незакрытая строка JSON");
    }
    Json parseValue() {
        skipSpace();
        if (peek() == '{') return parseObject();
        if (peek() == '[') return parseArray();
        if (peek() == '"') return Json(parseString());
        if (peek() == 't' && text_.compare(pos_, 4, "true") == 0) { pos_ += 4; return Json(true); }
        if (peek() == 'f' && text_.compare(pos_, 5, "false") == 0) { pos_ += 5; return Json(false); }
        if (peek() == 'n' && text_.compare(pos_, 4, "null") == 0) { pos_ += 4; return Json(); }
        const std::size_t start = pos_;
        if (peek() == '-') ++pos_;
        while (std::isdigit(static_cast<unsigned char>(peek()))) ++pos_;
        if (peek() == '.') { ++pos_; while (std::isdigit(static_cast<unsigned char>(peek()))) ++pos_; }
        if (peek() == 'e' || peek() == 'E') {
            ++pos_; if (peek() == '+' || peek() == '-') ++pos_;
            while (std::isdigit(static_cast<unsigned char>(peek()))) ++pos_;
        }
        if (start == pos_) throw std::runtime_error("Неизвестное значение JSON");
        return Json(std::stod(text_.substr(start, pos_ - start)));
    }
    Json parseArray() {
        expect('[');
        Json::Array arr;
        if (consume(']')) return Json(std::move(arr));
        do { arr.push_back(parseValue()); } while (consume(','));
        expect(']');
        return Json(std::move(arr));
    }
    Json parseObject() {
        expect('{');
        Json::Object obj;
        if (consume('}')) return Json(std::move(obj));
        do {
            skipSpace();
            if (peek() != '"') throw std::runtime_error("Ожидался ключ объекта JSON");
            std::string key = parseString();
            expect(':');
            obj.emplace(std::move(key), parseValue());
        } while (consume(','));
        expect('}');
        return Json(std::move(obj));
    }
};

inline std::string jsonEscape(const std::string& input) {
    std::ostringstream out;
    for (unsigned char c : input) {
        switch (c) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b"; break;
            case '\f': out << "\\f"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (c < 0x20) out << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c) << std::dec;
                else out << static_cast<char>(c);
        }
    }
    return out.str();
}

// -----------------------------------------------------------------------------
// Settings (Singleton, like ConfigurationManager in the C# project).
// -----------------------------------------------------------------------------

} // namespace war
