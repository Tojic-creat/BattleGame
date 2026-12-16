#include <algorithm>
#include <array>
#include <chrono>
#include <ctime>
#include <cstdlib>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <iostream>
#include <map>
#include <limits>
#include <memory>
#include <random>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <variant>
#include <unordered_map>
#include <vector>


#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef PROJECT_WAR_GUI
#include <mmsystem.h>
#endif
#endif

namespace war {

// -----------------------------------------------------------------------------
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

std::string jsonEscape(const std::string& input) {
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
class ConfigurationManager {
public:
    static ConfigurationManager& instance() {
        static ConfigurationManager value;
        return value;
    }
    bool damageLoggingEnabled{true};
    bool deathBeepEnabled{true};
    // Optional path to a user-provided WAV file (stored as UTF-8). Empty = system beep.
    std::string deathSoundPath;
private:
    ConfigurationManager() = default;
};

// Plays a custom WAV file in the Qt Windows build. The path is stored as UTF-8;
// the built-in system sound remains the fallback when no file is selected.
inline void playDeathSound(bool preview = false) {
    auto& config = ConfigurationManager::instance();
    if (!config.deathBeepEnabled && !preview) return;
#ifdef _WIN32
#ifdef PROJECT_WAR_GUI
    if (!config.deathSoundPath.empty()) {
        try {
            const std::filesystem::path soundPath = std::filesystem::u8path(config.deathSoundPath);
            if (PlaySoundW(soundPath.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT)) return;
        } catch (...) {
            // Fall through to the system sound if the selected path is invalid.
        }
    }
    MessageBeep(MB_ICONEXCLAMATION);
#else
    std::cout << '\a' << std::flush;
#endif
#else
    std::cout << '\a' << std::flush;
#endif
}

// -----------------------------------------------------------------------------
// Domain model: units, inheritance and virtual dispatch.
// -----------------------------------------------------------------------------
class Unit {
public:
    Unit(int maxHealth, int attack, int defense, int cost)
        : health_(maxHealth), maxHealth_(maxHealth), attack_(attack), defense_(defense), cost_(cost) {}
    virtual ~Unit() = default;

    virtual int health() const { return health_; }
    virtual void setHealth(int value) { health_ = std::clamp(value, 0, maxHealth_); }
    virtual int maxHealth() const { return maxHealth_; }
    virtual int attackDamage() const { return attack_; }
    virtual int defense() const { return defense_; }
    virtual int cost() const { return cost_; }
    virtual std::string typeName() const = 0;
    virtual std::shared_ptr<Unit> clone() const { return nullptr; }
    virtual bool canBeCloned() const { return false; }
    virtual bool canBeHealed() const { return false; }
    virtual void takeDamage(int damage) {
        if (damage <= 0 || health() <= 0) return;
        const int actual = std::max(0, damage - defense());
        setHealth(std::max(0, health() - actual));
    }
    virtual void hit(Unit& target) {
        if (health() > 0 && target.health() > 0 && attackDamage() > 0)
            target.takeDamage(attackDamage());
    }
    virtual Unit* baseUnit() { return this; }
    virtual const Unit* baseUnit() const { return this; }

protected:
    int health_;
    int maxHealth_;
    int attack_;
    int defense_;
    int cost_;
};

class LightInfantry final : public Unit {
public:
    LightInfantry() : Unit(60, 15, 5, 25) {}
    std::string typeName() const override { return "LightInfantry"; }
    std::shared_ptr<Unit> clone() const override {
        auto copy = std::make_shared<LightInfantry>(); copy->setHealth(health()); return copy;
    }
    bool canBeCloned() const override { return true; }
    bool canBeHealed() const override { return true; }
    void hit(Unit& target) override;
};

class HeavyInfantry final : public Unit {
public:
    HeavyInfantry() : Unit(120, 25, 15, 50) {}
    std::string typeName() const override { return "HeavyInfantry"; }
};

// A light infantryman deals the same damage to heavy infantry as to a regular
// light infantryman. Heavy armour must not turn this particular attack into a
// one-point chip (or zero); use the regular infantry defence as the baseline.
inline void LightInfantry::hit(Unit& target) {
    if (health() <= 0 || target.health() <= 0 || attackDamage() <= 0) return;

    if (dynamic_cast<HeavyInfantry*>(target.baseUnit()) != nullptr) {
        const int regularInfantryDefence = LightInfantry().defense(); // 5
        const int damage = std::max(0, attackDamage() - regularInfantryDefence);
        target.setHealth(target.health() - damage);
        return;
    }

    target.takeDamage(attackDamage());
}

class Archer final : public Unit {
public:
    explicit Archer(int power = 25, int range = 10) : Unit(50, 10, 3, 40), power_(power), range_(range) {}
    std::string typeName() const override { return "Archer"; }
    int power() const { return power_; }
    int range() const { return range_; }
    std::shared_ptr<Unit> clone() const override {
        auto copy = std::make_shared<Archer>(power_, range_); copy->setHealth(health()); return copy;
    }
    bool canBeCloned() const override { return true; }
    bool canBeHealed() const override { return true; }
private:
    int power_;
    int range_;
};

class Healer final : public Unit {
public:
    Healer(int power = 10, int range = 1) : Unit(60, 4, 5, 60), power_(power), range_(range) {}
    std::string typeName() const override { return "Healer"; }
    int power() const { return power_; }
    int range() const { return range_; }
    bool canBeHealed() const override { return true; }
private:
    int power_;
    int range_;
};

class Wizard final : public Unit {
public:
    explicit Wizard(int cloneChance = 10) : Unit(50, 7, 4, 60), cloneChance_(cloneChance), range_(1) {}
    std::string typeName() const override { return "Wizard"; }
    int cloneChance() const { return cloneChance_; }
    int range() const { return range_; }
    bool canBeHealed() const override { return true; }
private:
    int cloneChance_;
    int range_;
};

// The original C# adapter delegates this object to MedievalRussia.dll.
// That DLL's implementation is not included as source, so the C++ class uses
// the public adapter contract: 200 HP, 10 defence, 0 attack, cost 50.
class GulyayGorod final : public Unit {
public:
    GulyayGorod() : Unit(200, 0, 10, 50) {}
    std::string typeName() const override { return "GulyayGorod"; }
    // Match the C# adapter: it exposes a read-only Health property. The
    // original setter intentionally does nothing, while TakeDamage delegates
    // directly to MedievalRussia.dll. The exact DLL formula is unavailable;
    // this port uses the common Unit defence formula as its best approximation.
    void setHealth(int) override {}
    void takeDamage(int damage) override {
        if (damage <= 0 || health_ <= 0) return;
        const int actual = std::max(0, damage - defense());
        health_ = std::max(0, health_ - actual);
    }
    void hit(Unit&) override {} // defensive structure does not attack
};

enum class BuffType { Shield, Helm, Horse, Spear };
std::string buffName(BuffType type) {
    switch (type) {
        case BuffType::Shield: return "Щит";
        case BuffType::Helm: return "Шлем";
        case BuffType::Horse: return "Конь";
        case BuffType::Spear: return "Копьё";
    }
    return "Бафф";
}

// Decorator base class. A decorated unit delegates health and damage handling
// to the wrapped unit and augments attack/defence values.
class BuffDecorator : public Unit {
public:
    explicit BuffDecorator(std::shared_ptr<Unit> inner)
        : Unit(1, 0, 0, inner ? inner->cost() : 0), inner_(std::move(inner)) {
        if (!inner_) throw std::invalid_argument("Декоратору нужен внутренний юнит");
    }
    int health() const override { return inner_->health(); }
    void setHealth(int value) override { inner_->setHealth(value); }
    int maxHealth() const override { return inner_->maxHealth(); }
    int attackDamage() const override { return inner_->attackDamage() + attackBonus(); }
    int defense() const override { return inner_->defense() + defenseBonus(); }
    int cost() const override { return inner_->cost(); }
    std::string typeName() const override { return inner_->typeName(); }
    std::shared_ptr<Unit> clone() const override { return inner_->clone(); }
    bool canBeCloned() const override { return inner_->canBeCloned(); }
    bool canBeHealed() const override { return inner_->canBeHealed(); }
    void takeDamage(int damage) override { inner_->takeDamage(damage); }
    // Match BuffDecoratorBase in the C# source: actions are forwarded to the
    // wrapped unit; the bonus values are exposed for stats/UI, while Hit itself
    // is delegated instead of being recalculated by the outer decorator.
    void hit(Unit& target) override { inner_->hit(target); }
    Unit* baseUnit() override { return inner_->baseUnit(); }
    const Unit* baseUnit() const override { return inner_->baseUnit(); }
    virtual int attackBonus() const = 0;
    virtual int defenseBonus() const = 0;
    virtual double removeChance() const = 0;
    virtual BuffType buffType() const = 0;
    const std::shared_ptr<Unit>& inner() const { return inner_; }
    std::shared_ptr<Unit> releaseInner() { return std::move(inner_); }
private:
    std::shared_ptr<Unit> inner_;
};

class ShieldBuff final : public BuffDecorator {
public:
    using BuffDecorator::BuffDecorator;
    int attackBonus() const override { return 0; }
    int defenseBonus() const override { return 3; }
    double removeChance() const override { return 0.20; }
    BuffType buffType() const override { return BuffType::Shield; }
};
class HelmBuff final : public BuffDecorator {
public:
    using BuffDecorator::BuffDecorator;
    int attackBonus() const override { return 0; }
    int defenseBonus() const override { return 2; }
    double removeChance() const override { return 0.15; }
    BuffType buffType() const override { return BuffType::Helm; }
};
class HorseBuff final : public BuffDecorator {
public:
    using BuffDecorator::BuffDecorator;
    int attackBonus() const override { return 2; }
    int defenseBonus() const override { return 1; }
    double removeChance() const override { return 0.25; }
    BuffType buffType() const override { return BuffType::Horse; }
};
class SpearBuff final : public BuffDecorator {
public:
    using BuffDecorator::BuffDecorator;
    int attackBonus() const override { return 3; }
    int defenseBonus() const override { return 0; }
    double removeChance() const override { return 0.10; }
    BuffType buffType() const override { return BuffType::Spear; }
};

std::shared_ptr<Unit> makeBuff(BuffType type, std::shared_ptr<Unit> unit) {
    switch (type) {
        case BuffType::Shield: return std::make_shared<ShieldBuff>(std::move(unit));
        case BuffType::Helm: return std::make_shared<HelmBuff>(std::move(unit));
        case BuffType::Horse: return std::make_shared<HorseBuff>(std::move(unit));
        case BuffType::Spear: return std::make_shared<SpearBuff>(std::move(unit));
    }
    return unit;
}

std::vector<BuffType> getBuffTypes(const std::shared_ptr<Unit>& unit) {
    std::vector<BuffType> result;
    auto current = unit;
    while (auto decorator = std::dynamic_pointer_cast<BuffDecorator>(current)) {
        result.push_back(decorator->buffType());
        current = decorator->inner();
    }
    return result;
}

bool hasBuff(const std::shared_ptr<Unit>& unit, BuffType type) {
    const auto buffs = getBuffTypes(unit);
    return std::find(buffs.begin(), buffs.end(), type) != buffs.end();
}

std::string buffList(const std::shared_ptr<Unit>& unit) {
    const auto buffs = getBuffTypes(unit);
    if (buffs.empty()) return {};
    std::ostringstream out;
    for (std::size_t i = 0; i < buffs.size(); ++i) {
        if (i) out << ", ";
        out << buffName(buffs[i]);
    }
    return out.str();
}

// -----------------------------------------------------------------------------
// Army and factory.
// -----------------------------------------------------------------------------
class Army {
public:
    explicit Army(std::string name = "Army") : name_(std::move(name)) {}
    const std::string& name() const { return name_; }
    void setName(std::string name) { name_ = std::move(name); }
    const std::vector<std::shared_ptr<Unit>>& units() const { return units_; }
    std::vector<std::shared_ptr<Unit>>& units() { return units_; }

    void add(std::shared_ptr<Unit> unit) {
        if (!unit) return;
        wideBridgeLanes_[unit.get()] = units_.size() % 3;
        units_.push_back(std::move(unit));
    }

    // Wide-bridge lane metadata is kept separately from vector order. This
    // allows a wizard to insert a clone immediately in front of itself in the
    // same lane without shifting the wizard into a neighbouring lane.
    std::size_t wideLaneAt(std::size_t index) const {
        if (index >= units_.size() || !units_[index]) return index % 3;
        const auto it = wideBridgeLanes_.find(units_[index].get());
        return it == wideBridgeLanes_.end() ? index % 3 : it->second;
    }

    std::size_t wideDepthAt(std::size_t index) const {
        if (index >= units_.size()) return 0;
        const std::size_t lane = wideLaneAt(index);
        std::size_t depth = 0;
        // Dead units do not occupy a cell. A living unit behind a fallen
        // front-line fighter immediately takes that fighter's depth position.
        for (std::size_t i = 0; i < index; ++i) {
            if (units_[i] && units_[i]->health() > 0 && wideLaneAt(i) == lane) ++depth;
        }
        return depth;
    }

    // Close empty vertical lanes on the wide bridge. Lane 0 is the uppermost
    // lane, so if it becomes empty, the surviving lanes move upward together.
    // Relative order and depth inside each lane are preserved.
    std::size_t compactWideLanes() {
        std::array<bool, 3> occupied{false, false, false};
        for (std::size_t i = 0; i < units_.size(); ++i) {
            if (!units_[i] || units_[i]->health() <= 0) continue;
            const std::size_t lane = wideLaneAt(i);
            if (lane < occupied.size()) occupied[lane] = true;
        }

        std::array<std::size_t, 3> newLane{0, 0, 0};
        std::size_t nextLane = 0;
        for (std::size_t lane = 0; lane < occupied.size(); ++lane) {
            if (occupied[lane]) newLane[lane] = nextLane++;
        }

        std::size_t movedUnits = 0;
        for (std::size_t i = 0; i < units_.size(); ++i) {
            const auto& unit = units_[i];
            if (!unit) continue;
            const std::size_t oldLane = wideLaneAt(i);
            const std::size_t replacementLane = oldLane < newLane.size() ? newLane[oldLane] : 0;
            if (oldLane != replacementLane && unit->health() > 0) ++movedUnits;
            wideBridgeLanes_[unit.get()] = replacementLane;
        }
        return movedUnits;
    }

    void setWideLane(Unit* unit, std::size_t lane) {
        if (unit && lane < 3) wideBridgeLanes_[unit] = lane;
    }

    bool defeated() const { return aliveCount() == 0; }
    int aliveCount() const {
        return static_cast<int>(std::count_if(units_.begin(), units_.end(), [](const auto& u) { return u && u->health() > 0; }));
    }
    int totalCost() const {
        int total = 0; for (const auto& u : units_) if (u) total += u->cost(); return total;
    }
    int totalHealth() const {
        int total = 0; for (const auto& u : units_) if (u && u->health() > 0) total += u->health(); return total;
    }
    bool replace(Unit* oldUnit, std::shared_ptr<Unit> replacement) {
        if (!replacement) return false;
        for (std::size_t i = 0; i < units_.size(); ++i) {
            if (units_[i].get() == oldUnit) {
                const std::size_t lane = wideLaneAt(i);
                wideBridgeLanes_.erase(oldUnit);
                units_[i] = std::move(replacement);
                wideBridgeLanes_[units_[i].get()] = lane;
                return true;
            }
        }
        return false;
    }
    bool insertBefore(Unit* before, std::shared_ptr<Unit> newUnit, bool keepBeforeLane = false) {
        if (!newUnit) return false;
        for (auto it = units_.begin(); it != units_.end(); ++it) {
            if (it->get() == before) {
                const std::size_t index = static_cast<std::size_t>(std::distance(units_.begin(), it));
                const std::size_t lane = keepBeforeLane ? wideLaneAt(index) : index % 3;
                wideBridgeLanes_[newUnit.get()] = lane;
                units_.insert(it, std::move(newUnit));
                return true;
            }
        }
        wideBridgeLanes_[newUnit.get()] = units_.size() % 3;
        units_.push_back(std::move(newUnit));
        return false;
    }
    bool contains(const Unit* unit) const {
        return std::any_of(units_.begin(), units_.end(), [unit](const auto& p) { return p.get() == unit; });
    }
    std::size_t removeDead() {
        const std::size_t before = units_.size();
        for (const auto& unit : units_) {
            if (!unit || unit->health() <= 0) {
                if (unit) wideBridgeLanes_.erase(unit.get());
            }
        }
        units_.erase(std::remove_if(units_.begin(), units_.end(), [](const auto& u) { return !u || u->health() <= 0; }), units_.end());
        return before - units_.size();
    }
private:
    std::string name_;
    std::vector<std::shared_ptr<Unit>> units_;
    std::unordered_map<const Unit*, std::size_t> wideBridgeLanes_;
};

class UnitFactory {
public:
    static std::shared_ptr<Unit> create(const std::string& type) {
        if (type == "LightInfantry") return std::make_shared<LightInfantry>();
        if (type == "HeavyInfantry") return std::make_shared<HeavyInfantry>();
        if (type == "Archer") return std::make_shared<Archer>();
        if (type == "Healer") return std::make_shared<Healer>();
        if (type == "Wizard") return std::make_shared<Wizard>();
        if (type == "GulyayGorod") return std::make_shared<GulyayGorod>();
        throw std::invalid_argument("Неизвестный тип юнита: " + type);
    }
    static std::vector<std::string> supportedTypes() {
        return {"LightInfantry", "HeavyInfantry", "Archer", "Healer", "Wizard", "GulyayGorod"};
    }
    static Army randomArmy(int budget, const std::string& name, std::mt19937& rng) {
        if (budget <= 0) throw std::invalid_argument("Бюджет должен быть положительным");
        Army army(name);
        int remaining = budget;
        const std::array<std::pair<std::string, int>, 6> units{{
            {"LightInfantry", 25}, {"HeavyInfantry", 50}, {"Archer", 40},
            {"Healer", 60}, {"Wizard", 60}, {"GulyayGorod", 50}
        }};
        while (true) {
            std::vector<std::string> affordable;
            for (const auto& [type, cost] : units) if (cost <= remaining) affordable.push_back(type);
            if (affordable.empty()) break;
            std::uniform_int_distribution<std::size_t> pick(0, affordable.size() - 1);
            auto unit = create(affordable[pick(rng)]);
            remaining -= unit->cost();
            army.add(std::move(unit));
        }
        return army;
    }
    static Army manualArmy(int budget, const std::string& name, const std::map<std::string, int>& counts) {
        if (budget <= 0) throw std::invalid_argument("Бюджет должен быть положительным");
        Army army(name);
        int spent = 0;
        // Keep the order used by ArmyConfigurator in the C# project. It matters
        // because unit positions affect the front line and special-ability range.
        for (const std::string& type : supportedTypes()) {
            auto found = counts.find(type);
            if (found == counts.end()) continue;
            const int count = found->second;
            if (count < 0) throw std::invalid_argument("Количество юнитов не может быть отрицательным");
            for (int i = 0; i < count; ++i) {
                auto unit = create(type);
                spent += unit->cost();
                if (spent > budget) throw std::invalid_argument("Стоимость армии превышает бюджет " + std::to_string(budget));
                army.add(std::move(unit));
            }
        }
        return army;
    }
};

enum class FormationType { Bridge, WideBridge, Wall };
std::string formationName(FormationType type) {
    switch (type) {
        case FormationType::Bridge: return "Узкий мост";
        case FormationType::WideBridge: return "Широкий мост (3 бойца)";
        case FormationType::Wall: return "Стенка на стенку";
    }
    return "Узкий мост";
}
std::string formationCode(FormationType type) {
    switch (type) {
        case FormationType::Bridge: return "BridgeFormation";
        case FormationType::WideBridge: return "WideBridgeFormation";
        case FormationType::Wall: return "WallFormation";
    }
    return "BridgeFormation";
}
FormationType parseFormation(const std::string& value) {
    if (value == "WideBridgeFormation" || value == "Широкий мост (3 бойца)") return FormationType::WideBridge;
    if (value == "WallFormation" || value == "Стенка на стенку") return FormationType::Wall;
    return FormationType::Bridge;
}

// -----------------------------------------------------------------------------
// Battlefield and formations.
// -----------------------------------------------------------------------------
class Battlefield {
public:
    Battlefield(Army& a, Army& b, FormationType formation = FormationType::Bridge)
        : a_(a), b_(b), formation_(formation), lastTotalHp_(a.totalHealth() + b.totalHealth()) {
        // Armies may have had units removed in the army builder before the
        // battle starts. Close any gaps in the three-column formation now.
        if (formation_ == FormationType::WideBridge) {
            a_.compactWideLanes();
            b_.compactWideLanes();
        }
    }

    FormationType formation() const { return formation_; }
    void setFormation(FormationType value) { formation_ = value; }
    bool isDraw() const { return isDraw_; }
    int roundsWithoutDamage() const { return roundsWithoutDamage_; }
    const std::vector<std::string>& allLogs() const { return allLogs_; }
    const std::vector<std::string>& roundLogs() const { return roundLogs_; }
    void setRound(int value) { currentRound_ = value; }

    void resolveCombat() {
        roundLogs_.clear();
        if (isDraw_) return;

        // First remove any dead units left by a loaded save or a previous
        // interaction. Their places are immediately taken by the next living
        // soldiers before the front lines are paired for combat.
        cleanupDead();
        if (a_.defeated() || b_.defeated()) return;

        auto frontsA = frontUnits(a_);
        auto frontsB = frontUnits(b_);
        const std::size_t lanes = std::max(frontsA.size(), frontsB.size());
        for (std::size_t lane = 0; lane < lanes; ++lane) {
            auto ua = lane < frontsA.size() ? frontsA[lane] : nullptr;
            auto ub = lane < frontsB.size() ? frontsB[lane] : nullptr;
            if (ua && ub && ua->health() > 0 && ub->health() > 0) {
                const int before = ub->health();
                ua->hit(*ub);
                const int after = ub->health();
                const int damage = std::max(0, before - after);
                log("АТАКА: " + describe(a_, ua) + " нанес урон " + std::to_string(damage)
                    + " HP юниту " + describe(b_, ub) + " (здоровье цели: "
                    + std::to_string(before) + " -> " + std::to_string(after) + " HP).");
                if (damage > 0) tryBreakTopBuff(ub);
            }
            if (a_.defeated() || b_.defeated()) { cleanupDead(); return; }
            if (ua && ub && ub->health() > 0 && ua->health() > 0) {
                const int before = ua->health();
                ub->hit(*ua);
                const int after = ua->health();
                const int damage = std::max(0, before - after);
                log("АТАКА: " + describe(b_, ub) + " нанес урон " + std::to_string(damage)
                    + " HP юниту " + describe(a_, ua) + " (здоровье цели: "
                    + std::to_string(before) + " -> " + std::to_string(after) + " HP).");
                if (damage > 0) tryBreakTopBuff(ua);
            }
            if (a_.defeated() || b_.defeated()) { cleanupDead(); return; }
        }

        activateAbilities(a_, b_);
        cleanupDead();
        checkDraw();
    }

private:
    enum class Ability { ArcherShot, Healing, Clone, Support };
    struct PendingAction {
        std::shared_ptr<Unit> owner;
        std::shared_ptr<Unit> target;
        Ability ability;
    };

    Army& a_;
    Army& b_;
    FormationType formation_;
    bool isDraw_{false};
    int roundsWithoutDamage_{0};
    int lastTotalHp_{0};
    int currentRound_{0};
    std::vector<std::string> allLogs_;
    std::vector<std::string> roundLogs_;
    static std::mt19937& randomEngine() {
        static std::mt19937 rng(std::random_device{}());
        return rng;
    }
    static double randomUnit() {
        std::uniform_real_distribution<double> dist(0.0, 1.0);
        return dist(randomEngine());
    }
    static std::string timestamp() {
        const auto now = std::chrono::system_clock::now();
        const std::time_t t = std::chrono::system_clock::to_time_t(now);
        std::tm tm{};
#ifdef _WIN32
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        std::ostringstream out; out << std::put_time(&tm, "%H:%M:%S"); return out.str();
    }
    static std::string localizedUnitName(const std::shared_ptr<Unit>& unit) {
        if (!unit) return "неизвестный юнит";
        const Unit* real = unit->baseUnit();
        if (dynamic_cast<const LightInfantry*>(real)) return "лёгкий пехотинец";
        if (dynamic_cast<const HeavyInfantry*>(real)) return "тяжёлый пехотинец";
        if (dynamic_cast<const Archer*>(real)) return "лучник";
        if (dynamic_cast<const Healer*>(real)) return "лекарь";
        if (dynamic_cast<const Wizard*>(real)) return "волшебник";
        if (dynamic_cast<const GulyayGorod*>(real)) return "Гуляй-город";
        return unit->typeName();
    }
    std::string describe(const Army& army, const std::shared_ptr<Unit>& unit) const {
        if (!unit) return "неизвестный юнит";
        std::size_t unitNumber = 0;
        for (std::size_t i = 0; i < army.units().size(); ++i) {
            if (army.units()[i].get() == unit.get()) { unitNumber = i + 1; break; }
        }
        return "команда «" + army.name() + "», " + localizedUnitName(unit)
            + " №" + std::to_string(unitNumber) + " (HP "
            + std::to_string(unit->health()) + "/" + std::to_string(unit->maxHealth()) + ")";
    }
    std::string describe(const std::shared_ptr<Unit>& unit) const {
        if (!unit) return "неизвестный юнит";
        return describe(armyContaining(unit.get()), unit);
    }
    void log(const std::string& message) {
        std::string line = "[Раунд " + std::to_string(currentRound_) + "] " + timestamp() + " " + message;
        roundLogs_.push_back(line);
        allLogs_.push_back(line);
        if (ConfigurationManager::instance().damageLoggingEnabled) {
            std::ofstream file("damage.log", std::ios::app);
            if (file) file << line << '\n';
        }
    }
    std::vector<std::shared_ptr<Unit>> frontUnits(const Army& army) const {
        std::vector<std::shared_ptr<Unit>> result;
        const auto& units = army.units();
        if (formation_ == FormationType::Bridge) {
            for (const auto& unit : units) if (unit && unit->health() > 0) { result.push_back(unit); break; }
            return result;
        }
        if (formation_ == FormationType::WideBridge) {
            result.resize(3);
            for (int column = 0; column < 3; ++column) {
                for (std::size_t i = 0; i < units.size(); ++i) {
                    if (army.wideLaneAt(i) == static_cast<std::size_t>(column)
                        && units[i] && units[i]->health() > 0) {
                        result[column] = units[i];
                        break;
                    }
                }
            }
            return result;
        }
        for (const auto& unit : units) if (unit && unit->health() > 0) result.push_back(unit);
        return result;
    }
    bool canUseSpecialAbility(const Army& own, const Army& enemy, std::size_t index) const {
        if (index >= own.units().size()) return false;
        if (formation_ == FormationType::Bridge) return index > 0;
        if (formation_ == FormationType::WideBridge) {
            const std::size_t column = own.wideLaneAt(index);
            for (std::size_t i = 0; i < index; ++i) {
                if (own.wideLaneAt(i) == column && own.units()[i] && own.units()[i]->health() > 0)
                    return true;
            }
            return false;
        }
        auto enemyFronts = frontUnits(enemy);
        return !(index < enemyFronts.size() && enemyFronts[index] && enemyFronts[index]->health() > 0);
    }
    static bool isHeavy(const std::shared_ptr<Unit>& unit) {
        return unit && dynamic_cast<HeavyInfantry*>(unit->baseUnit()) != nullptr;
    }

    // The positions used here are the same positions used by BattleSceneWidget:
    // Bridge/Wall are one-dimensional lines; WideBridge is a grid of 3 lanes.
    // A one-cell radius includes the eight surrounding cells on the wide bridge.
    bool withinAbilityRange(const Army& army, std::size_t first,
                            std::size_t second, int range) const {
        const std::size_t armySize = army.units().size();
        if (first == second || first >= armySize || second >= armySize || range < 1)
            return false;

        if (formation_ != FormationType::WideBridge) {
            const std::size_t distance = first > second ? first - second : second - first;
            return distance <= static_cast<std::size_t>(range);
        }

        const std::size_t firstRow = army.wideDepthAt(first);
        const std::size_t firstColumn = army.wideLaneAt(first);
        const std::size_t secondRow = army.wideDepthAt(second);
        const std::size_t secondColumn = army.wideLaneAt(second);
        const std::size_t rowDistance = firstRow > secondRow ? firstRow - secondRow : secondRow - firstRow;
        const std::size_t columnDistance = firstColumn > secondColumn
            ? firstColumn - secondColumn : secondColumn - firstColumn;
        return rowDistance <= static_cast<std::size_t>(range)
            && columnDistance <= static_cast<std::size_t>(range);
    }

    static bool isHealable(const std::shared_ptr<Unit>& unit, const Unit* healer, int& missing) {
        if (!unit || unit->health() <= 0 || unit->baseUnit() == healer)
            return false;

        // Only light infantry and archers can be healed. Heavy infantry,
        // wizards, healers and Gulyay-Gorod are deliberately excluded.
        Unit* real = unit->baseUnit();
        if (dynamic_cast<LightInfantry*>(real) == nullptr
            && dynamic_cast<Archer*>(real) == nullptr)
            return false;

        missing = unit->maxHealth() - unit->health();
        return missing > 0;
    }

    std::shared_ptr<Unit> findBestHealTarget(const Army& army, std::size_t healerIndex,
                                            const Healer& healer) const {
        std::shared_ptr<Unit> best;
        int bestMissing = 0;
        for (std::size_t i = 0; i < army.units().size(); ++i) {
            const auto& candidate = army.units()[i];
            int missing = 0;
            if (!isHealable(candidate, &healer, missing)) continue;
            if (!withinAbilityRange(army, healerIndex, i, healer.range())) continue;
            if (missing > bestMissing) {
                bestMissing = missing;
                best = candidate;
            }
        }
        return best;
    }

    std::shared_ptr<Unit> findBestCloneTarget(const Army& army, std::size_t wizardIndex,
                                              const Wizard& wizard) const {
        std::shared_ptr<Unit> best;
        int bestHealth = 0;
        for (std::size_t i = 0; i < army.units().size(); ++i) {
            const auto& unit = army.units()[i];
            if (!unit || unit->health() <= 0 || unit->baseUnit() == &wizard) continue;

            Unit* real = unit->baseUnit();
            // Explicit whitelist: only light infantry and archers are cloneable.
            if (dynamic_cast<LightInfantry*>(real) == nullptr
                && dynamic_cast<Archer*>(real) == nullptr)
                continue;

            if (!withinAbilityRange(army, wizardIndex, i, wizard.range()))
                continue;

            if (unit->health() > bestHealth) {
                bestHealth = unit->health();
                best = unit;
            }
        }
        return best;
    }

    std::shared_ptr<Unit> findAdjacentHeavy(const Army& army, std::size_t lightIndex) const {
        std::shared_ptr<Unit> best;
        std::size_t bestDistance = std::numeric_limits<std::size_t>::max();
        for (std::size_t i = 0; i < army.units().size(); ++i) {
            const auto& candidate = army.units()[i];
            if (!candidate || candidate->health() <= 0 || !isHeavy(candidate)) continue;
            if (!withinAbilityRange(army, lightIndex, i, 1)) continue;

            // Prefer a directly adjacent unit over a diagonal neighbour.
            std::size_t distance = i > lightIndex ? i - lightIndex : lightIndex - i;
            if (formation_ == FormationType::WideBridge) {
                const std::size_t rowA = army.wideDepthAt(lightIndex), colA = army.wideLaneAt(lightIndex);
                const std::size_t rowB = army.wideDepthAt(i), colB = army.wideLaneAt(i);
                const std::size_t dr = rowA > rowB ? rowA - rowB : rowB - rowA;
                const std::size_t dc = colA > colB ? colA - colB : colB - colA;
                distance = dr + dc;
            }
            if (distance < bestDistance) {
                bestDistance = distance;
                best = candidate;
            }
        }
        return best;
    }

    void collectAbilities(Army& attacker, Army& defender, std::vector<PendingAction>& pending) {
        for (std::size_t i = 0; i < attacker.units().size(); ++i) {
            auto owner = attacker.units()[i];
            if (!owner || owner->health() <= 0) continue;
            Unit* real = owner->baseUnit();

            if (auto* archer = dynamic_cast<Archer*>(real)) {
                // Archer positioning rules remain formation-dependent. Queue a null
                // target when unavailable so the attempt is still visible in the log.
                if (!canUseSpecialAbility(attacker, defender, i) || defender.units().empty()) {
                    pending.push_back({owner, nullptr, Ability::ArcherShot});
                    continue;
                }
                const int remainingRange = archer->range() - static_cast<int>(i);
                if (remainingRange < 0) {
                    pending.push_back({owner, nullptr, Ability::ArcherShot});
                    continue;
                }
                const int maxIndex = std::min(remainingRange, static_cast<int>(defender.units().size()) - 1);
                std::vector<std::shared_ptr<Unit>> candidates;
                for (int j = 0; j <= maxIndex; ++j) {
                    const auto& candidate = defender.units()[static_cast<std::size_t>(j)];
                    if (candidate && candidate->health() > 0) candidates.push_back(candidate);
                }
                if (candidates.empty()) {
                    pending.push_back({owner, nullptr, Ability::ArcherShot});
                } else {
                    std::uniform_int_distribution<std::size_t> pick(0, candidates.size() - 1);
                    pending.push_back({owner, candidates[pick(randomEngine())], Ability::ArcherShot});
                }
            } else if (auto* healer = dynamic_cast<Healer*>(real)) {
                // Healing depends only on a valid ally within one cell, not on
                // whether the healer happens to be at the front of a formation.
                pending.push_back({owner, findBestHealTarget(attacker, i, *healer), Ability::Healing});
            } else if (auto* wizard = dynamic_cast<Wizard*>(real)) {
                pending.push_back({owner, findBestCloneTarget(attacker, i, *wizard), Ability::Clone});
            } else if (dynamic_cast<LightInfantry*>(real)) {
                // Light infantry supports an adjacent heavy in every formation.
                auto heavy = findAdjacentHeavy(attacker, i);
                if (heavy) pending.push_back({owner, heavy, Ability::Support});
            }
        }
    }

    Army& armyContaining(Unit* unit) {
        if (a_.contains(unit)) return a_;
        return b_;
    }
    const Army& armyContaining(const Unit* unit) const {
        if (a_.contains(unit)) return a_;
        return b_;
    }

    void activateAbilities(Army& attacker, Army& defender) {
        std::vector<PendingAction> pending;
        collectAbilities(attacker, defender, pending);
        collectAbilities(defender, attacker, pending);

        // This heading is emitted on every round, even if neither army has a
        // unit that can currently use a special ability.
        log("СПЕЦИАЛЬНЫЕ СПОСОБНОСТИ:");
        if (pending.empty()) {
            log("— В этом раунде нет доступных применений.");
            return;
        }

        std::vector<Unit*> processedSupportTargets;
        for (const auto& action : pending) {
            if (!action.owner || action.owner->health() <= 0) continue;
            Unit* realOwner = action.owner->baseUnit();

            if (action.ability == Ability::ArcherShot) {
                auto* archer = dynamic_cast<Archer*>(realOwner);
                if (!archer) continue;
                if (!action.target || action.target->health() <= 0) {
                    log("ВЫСТРЕЛ: " + describe(action.owner) + " — нет доступной цели или позиция закрыта построением.");
                    continue;
                }
                const int before = action.target->health();
                action.target->takeDamage(archer->power());
                const int after = action.target->health();
                const int damage = std::max(0, before - after);
                log("ВЫСТРЕЛ: " + describe(action.owner) + " нанес урон " + std::to_string(damage)
                    + " HP противнику " + describe(action.target) + " (здоровье цели: "
                    + std::to_string(before) + " -> " + std::to_string(after) + " HP).");
                if (damage > 0) tryBreakTopBuff(action.target);

            } else if (action.ability == Ability::Healing) {
                auto* healer = dynamic_cast<Healer*>(realOwner);
                if (!healer) continue;
                if (!action.target || action.target->health() <= 0) {
                    log("ЛЕЧЕНИЕ: " + describe(action.owner)
                        + " — нет повреждённого лёгкого пехотинца или лучника в радиусе 1 клетки.");
                    continue;
                }
                // The healer has a 50% chance to successfully heal each eligible ally.
                if (std::uniform_int_distribution<int>(0, 99)(randomEngine()) >= 50) {
                    log("ЛЕЧЕНИЕ: " + describe(action.owner) + " — попытка не сработала (шанс 50%).");
                    continue;
                }
                if (action.target->health() >= action.target->maxHealth()) {
                    log("ЛЕЧЕНИЕ: выбранный союзник уже восстановил здоровье.");
                    continue;
                }
                const int before = action.target->health();
                const int after = std::min(action.target->maxHealth(), before + healer->power());
                action.target->setHealth(after);
                const int healed = after - before;
                log("ЛЕЧЕНИЕ: " + describe(action.owner) + " восстановил " + std::to_string(healed)
                    + " HP союзнику " + describe(action.target) + ".");

            } else if (action.ability == Ability::Clone) {
                auto* wizard = dynamic_cast<Wizard*>(realOwner);
                if (!wizard) continue;
                if (!action.target || action.target->health() <= 0) {
                    log("КЛОНИРОВАНИЕ: " + describe(action.owner)
                        + " — рядом нет лёгкого пехотинца или лучника для клонирования.");
                    continue;
                }
                if (std::uniform_int_distribution<int>(0, 99)(randomEngine()) < wizard->cloneChance()) {
                    auto clone = action.target->clone();
                    if (clone) {
                        const int copiedHealth = action.target->health();
                        Army& ownerArmy = armyContaining(action.owner.get());
                        // Insert immediately before the wizard: the clone takes the
                        // wizard's previous position and therefore stands in front.
                        ownerArmy.insertBefore(action.owner.get(), clone, formation_ == FormationType::WideBridge);
                        log("КЛОНИРОВАНИЕ: " + describe(action.owner) + " создал копию юнита "
                            + localizedUnitName(action.target) + " (исходный юнит: " + describe(action.target)
                            + ") с HP=" + std::to_string(copiedHealth) + " и поставил её перед собой.");
                    } else {
                        log("КЛОНИРОВАНИЕ: не удалось создать копию.");
                    }
                } else {
                    log("КЛОНИРОВАНИЕ: " + describe(action.owner) + " — неудача (шанс "
                        + std::to_string(wizard->cloneChance()) + "%).");
                }

            } else if (action.ability == Ability::Support) {
                if (!action.target || dynamic_cast<LightInfantry*>(realOwner) == nullptr || !isHeavy(action.target)) continue;
                Unit* heavyBase = action.target->baseUnit();
                if (std::find(processedSupportTargets.begin(), processedSupportTargets.end(), heavyBase)
                    != processedSupportTargets.end()) {
                    continue; // One support buff per heavy infantryman per round.
                }
                processedSupportTargets.push_back(heavyBase);
                std::vector<BuffType> available;
                for (BuffType type : {BuffType::Shield, BuffType::Helm, BuffType::Horse, BuffType::Spear}) {
                    if (!hasBuff(action.target, type)) available.push_back(type);
                }
                if (available.empty()) {
                    log("БАФФ: " + describe(action.target) + " уже имеет все доступные усиления.");
                    continue;
                }
                std::uniform_int_distribution<std::size_t> pick(0, available.size() - 1);
                const BuffType chosen = available[pick(randomEngine())];
                auto decorated = makeBuff(chosen, action.target);
                Army& targetArmy = armyContaining(action.target.get());
                if (!targetArmy.replace(action.target.get(), decorated)) {
                    log("БАФФ: не удалось обновить запись тяжёлого пехотинца в армии.");
                    continue;
                }
                const auto [atk, def] = buffBonuses(chosen);
                std::string bonus;
                if (atk > 0) bonus += "+" + std::to_string(atk) + " АТК";
                if (def > 0) {
                    if (!bonus.empty()) bonus += ", ";
                    bonus += "+" + std::to_string(def) + " ЗАЩ";
                }
                log("БАФФ: " + describe(action.owner) + " усилил союзника " + describe(decorated)
                    + ": получен бафф «" + buffName(chosen) + "»"
                    + (bonus.empty() ? std::string{} : " (" + bonus + ")") + ".");
            }
        }
    }
    static std::pair<int, int> buffBonuses(BuffType type) {
        switch (type) {
            case BuffType::Shield: return {0, 3};
            case BuffType::Helm: return {0, 2};
            case BuffType::Horse: return {2, 1};
            case BuffType::Spear: return {3, 0};
        }
        return {0, 0};
    }
    void tryBreakTopBuff(const std::shared_ptr<Unit>& target) {
        auto buff = std::dynamic_pointer_cast<BuffDecorator>(target);
        if (!buff || randomUnit() >= buff->removeChance()) return;
        const std::string targetDescription = describe(target);
        auto inner = buff->releaseInner();
        Army& targetArmy = armyContaining(target.get());
        targetArmy.replace(target.get(), inner);
        log("БАФФ: с юнита " + targetDescription + " снят бафф «" + buffName(buff->buffType()) + "».");
    }
    void cleanupDead() {
        auto removeFrom = [this](Army& army) {
            const auto& beforeUnits = army.units();
            bool deadBeforeLiving = false;
            bool survivorWasBehindDead = false;
            std::array<bool, 3> deadSeenInWideLane{false, false, false};
            bool survivorBehindDeadInWideLane = false;

            for (std::size_t i = 0; i < beforeUnits.size(); ++i) {
                const auto& unit = beforeUnits[i];
                const bool dead = !unit || unit->health() <= 0;
                if (dead) {
                    deadBeforeLiving = true;
                    if (formation_ == FormationType::WideBridge) {
                        const std::size_t lane = army.wideLaneAt(i);
                        if (lane < deadSeenInWideLane.size()) deadSeenInWideLane[lane] = true;
                    }
                    if (unit && unit->health() <= 0) {
                        log("ПОГИБ: " + describe(army, unit) + ".");
                        playDeathSound();
                    }
                    continue;
                }

                if (deadBeforeLiving) survivorWasBehindDead = true;
                if (formation_ == FormationType::WideBridge) {
                    const std::size_t lane = army.wideLaneAt(i);
                    if (lane < deadSeenInWideLane.size() && deadSeenInWideLane[lane])
                        survivorBehindDeadInWideLane = true;
                }
            }

            army.removeDead();
            bool formationAdvanced = survivorWasBehindDead;
            if (formation_ == FormationType::WideBridge) {
                const std::size_t movedToUpperLanes = army.compactWideLanes();
                formationAdvanced = survivorBehindDeadInWideLane || movedToUpperLanes > 0;
            }

            if (formationAdvanced && army.aliveCount() > 0) {
                log("ПЕРЕСТРОЕНИЕ: команда «" + army.name()
                    + "» продвинула бойцов вперёд и заняла освободившиеся передние позиции.");
            }
        };
        removeFrom(a_);
        removeFrom(b_);
    }
    void checkDraw() {
        const int current = a_.totalHealth() + b_.totalHealth();
        if (current != lastTotalHp_) {
            lastTotalHp_ = current;
            roundsWithoutDamage_ = 0;
            return;
        }
        ++roundsWithoutDamage_;
        if (roundsWithoutDamage_ >= 10) {
            isDraw_ = true;
            log("НИЧЬЯ: 10 раундов без изменения суммарного здоровья");
        }
    }
};

// -----------------------------------------------------------------------------
// Save/load. The field names match the original C# JSON format, so existing
// project_war saved_games/*.json files can be opened by this version.
// -----------------------------------------------------------------------------
struct SavedGame {
    Army army1;
    Army army2;
    int round{0};
    FormationType formation{FormationType::Bridge};
};

std::string serializeArmy(const Army& army) {
    std::ostringstream out;
    out << "{\n  \"Name\": \"" << jsonEscape(army.name()) << "\",\n  \"Units\": [";
    for (std::size_t i = 0; i < army.units().size(); ++i) {
        const auto& u = army.units()[i];
        if (i) out << ',';
        out << "\n    {\"Health\": " << u->health()
            << ", \"WideBridgeLane\": " << army.wideLaneAt(i)
            << ", \"AttackDamage\": " << u->attackDamage()
            << ", \"Defense\": " << u->defense()
            << ", \"Cost\": " << u->cost()
            << ", \"Type\": \"" << u->typeName() << "\", \"IsAlive\": " << (u->health() > 0 ? "true" : "false")
            << ", \"Buffs\": [";
        const auto buffs = getBuffTypes(u);
        for (std::size_t j = 0; j < buffs.size(); ++j) {
            if (j) out << ", ";
            out << "\"" << jsonEscape(buffName(buffs[j])) << "\"";
        }
        out << "]}";
    }
    out << "\n  ],\n  \"TotalCost\": " << army.totalCost() << "\n}";
    return out.str();
}

std::string serializeGame(const Army& a, const Army& b, int round, FormationType formation) {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream date; date << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    std::ostringstream out;
    out << "{\n\"Army1\": " << serializeArmy(a) << ",\n\"Army2\": " << serializeArmy(b)
        << ",\n\"RoundNumber\": " << round
        << ",\n\"FormationType\": \"" << formationCode(formation)
        << "\",\n\"SaveDate\": \"" << date.str() << "\"\n}";
    return out.str();
}

std::string getString(const Json& obj, const std::string& key, const std::string& fallback = {}) {
    const Json* value = obj.find(key); return value ? value->stringValue(fallback) : fallback;
}
int getInt(const Json& obj, const std::string& key, int fallback = 0) {
    const Json* value = obj.find(key); return value ? value->intValue(fallback) : fallback;
}
bool getBool(const Json& obj, const std::string& key, bool fallback = false) {
    const Json* value = obj.find(key); return value ? value->boolValue(fallback) : fallback;
}

Army deserializeArmy(const Json& data) {
    Army army(getString(data, "Name", "Restored Army"));
    const Json* units = data.find("Units");
    if (!units || !units->arrayValue()) return army;
    for (const Json& row : *units->arrayValue()) {
        const std::string type = getString(row, "Type", "Unknown");
        const int health = getInt(row, "Health", 0);
        const bool alive = getBool(row, "IsAlive", true);
        if (!alive) continue;
        auto unit = UnitFactory::create(type);
        unit->setHealth(health);
        std::vector<std::string> buffs;
        if (const Json* values = row.find("Buffs")) {
            if (const auto* array = values->arrayValue())
                for (const Json& buff : *array) buffs.push_back(buff.stringValue());
        }
        for (auto it = buffs.rbegin(); it != buffs.rend(); ++it) {
            if (*it == "Щит") unit = makeBuff(BuffType::Shield, unit);
            else if (*it == "Шлем") unit = makeBuff(BuffType::Helm, unit);
            else if (*it == "Конь") unit = makeBuff(BuffType::Horse, unit);
            else if (*it == "Копьё") unit = makeBuff(BuffType::Spear, unit);
        }
        army.add(std::move(unit));
        if (const Json* lane = row.find("WideBridgeLane")) {
            army.setWideLane(army.units().back().get(), static_cast<std::size_t>(std::clamp(lane->intValue(0), 0, 2)));
        }
    }
    return army;
}

SavedGame deserializeGame(const std::string& text) {
    Json root = JsonParser(text).parse();
    const Json* army1 = root.find("Army1");
    const Json* army2 = root.find("Army2");
    if (!army1 || !army2) throw std::runtime_error("В файле отсутствуют Army1 или Army2");
    SavedGame state{deserializeArmy(*army1), deserializeArmy(*army2), getInt(root, "RoundNumber", 0), parseFormation(getString(root, "FormationType", "BridgeFormation"))};
    return state;
}

void saveGame(const std::filesystem::path& path, const Army& a, const Army& b, int round, FormationType formation) {
    if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path());
    std::ofstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("Не удалось открыть файл для записи: " + path.string());
    file << serializeGame(a, b, round, formation);
    if (!file) throw std::runtime_error("Ошибка записи сохранения");
}
SavedGame loadGame(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("Не удалось открыть сохранение: " + path.string());
    std::ostringstream data; data << file.rdbuf();
    return deserializeGame(data.str());
}

// -----------------------------------------------------------------------------
// Game session, command history (undo/redo) and console interface.
// -----------------------------------------------------------------------------
class GameSession {
public:
    Army army1;
    Army army2;
    int round{0};
    FormationType formation{FormationType::Bridge};
    std::unique_ptr<Battlefield> battlefield;
    std::vector<std::string> undoStack;
    std::vector<std::string> redoStack;

    GameSession(Army a, Army b, int startRound = 0, FormationType f = FormationType::Bridge)
        : army1(std::move(a)), army2(std::move(b)), round(startRound), formation(f) { resetBattlefield(); }
    void resetBattlefield() {
        battlefield = std::make_unique<Battlefield>(army1, army2, formation);
        battlefield->setRound(round);
    }
    bool gameOver() const { return army1.defeated() || army2.defeated() || (battlefield && battlefield->isDraw()); }
    void remember() {
        undoStack.push_back(serializeGame(army1, army2, round, formation));
        redoStack.clear();
    }
    bool undo() {
        if (undoStack.empty()) return false;
        redoStack.push_back(serializeGame(army1, army2, round, formation));
        auto previous = deserializeGame(undoStack.back());
        undoStack.pop_back();
        restore(std::move(previous));
        return true;
    }
    bool redo() {
        if (redoStack.empty()) return false;
        undoStack.push_back(serializeGame(army1, army2, round, formation));
        auto next = deserializeGame(redoStack.back());
        redoStack.pop_back();
        restore(std::move(next));
        return true;
    }
    void restore(SavedGame state) {
        army1 = std::move(state.army1);
        army2 = std::move(state.army2);
        round = state.round;
        formation = state.formation;
        resetBattlefield();
    }
    void step() {
        if (gameOver()) return;
        remember();
        ++round;
        battlefield->setRound(round);
        battlefield->resolveCombat();
    }
    void setFormation(FormationType value) {
        remember();
        formation = value;
        battlefield->setFormation(value);
    }
};

std::string trim(std::string value) {
    auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), notSpace));
    value.erase(std::find_if(value.rbegin(), value.rend(), notSpace).base(), value.end());
    return value;
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    std::getline(std::cin, value);
    return trim(value);
}
int readInt(const std::string& prompt, int defaultValue, int minValue, int maxValue) {
    while (true) {
        std::string input = readLine(prompt);
        if (input.empty()) return defaultValue;
        try {
            std::size_t used = 0;
            int value = std::stoi(input, &used);
            if (used == input.size() && value >= minValue && value <= maxValue) return value;
        } catch (...) {}
        std::cout << "Введите целое число от " << minValue << " до " << maxValue << ".\n";
    }
}

class ConsoleGame {
public:
    ConsoleGame() : rng_(std::random_device{}()) {}
    void run() {
        bool running = true;
        while (running) {
            std::cout << "\n========== PROJECT WAR (C++) ==========\n"
                      << "1. Новая игра\n2. Загрузить сохранение\n3. Выход\n4. Настройки\n";
            const std::string choice = readLine("Ваш выбор: ");
            if (std::cin.eof()) { running = false; continue; }
            if (choice == "1") startNewGame();
            else if (choice == "2") loadExistingGame();
            else if (choice == "4") settingsMenu();
            else if (choice == "3") running = false;
            else std::cout << "Неизвестный пункт меню.\n";
        }
    }
private:
    std::mt19937 rng_;

    Army configureArmy(const std::string& label) {
        std::cout << "\n--- Настройка " << label << " ---\n";
        const int budget = readInt("Бюджет (по умолчанию 500): ", 500, 1, 10000);
        std::string name = readLine("Имя армии (Enter = " + label + "): ");
        if (name.empty()) name = label;
        std::string mode = readLine("Способ создания: r — случайно, m — вручную [r]: ");
        if (mode != "m" && mode != "M" && mode != "manual") return UnitFactory::randomArmy(budget, name, rng_);

        while (true) {
            std::cout << "\nКоличество юнитов (0 — пропустить):\n";
            std::map<std::string, int> counts;
            counts["LightInfantry"] = readInt("Лёгкая пехота (25): ", 0, 0, 10000);
            counts["HeavyInfantry"] = readInt("Тяжёлая пехота (50): ", 0, 0, 10000);
            counts["Archer"] = readInt("Лучники (40): ", 0, 0, 10000);
            counts["Healer"] = readInt("Лекари (60): ", 0, 0, 10000);
            counts["Wizard"] = readInt("Маги (60): ", 0, 0, 10000);
            counts["GulyayGorod"] = readInt("Гуляй-город (50): ", 0, 0, 10000);
            try {
                return UnitFactory::manualArmy(budget, name, counts);
            } catch (const std::exception& e) {
                std::cout << "Ошибка сборки армии: " << e.what() << ". Попробуйте ещё раз.\n";
            }
        }
    }

    FormationType chooseFormation() {
        std::cout << "\nПостроение:\n1. Узкий мост\n2. Широкий мост (3 бойца)\n3. Стенка на стенку\n";
        const std::string choice = readLine("Ваш выбор [1]: ");
        if (choice == "2") return FormationType::WideBridge;
        if (choice == "3") return FormationType::Wall;
        return FormationType::Bridge;
    }
    void startNewGame() {
        try {
            Army a = configureArmy("Армия A");
            Army b = configureArmy("Армия B");
            auto formation = chooseFormation();
            std::cout << "\nСозданы армии: " << a.name() << " (" << a.units().size() << " юнитов, " << a.totalCost()
                      << " очков) VS " << b.name() << " (" << b.units().size() << " юнитов, " << b.totalCost() << " очков).\n";
            GameSession session(std::move(a), std::move(b), 0, formation);
            battleMenu(session);
        } catch (const std::exception& e) { std::cout << "Ошибка создания игры: " << e.what() << '\n'; }
    }
    void loadExistingGame() {
        const std::filesystem::path dir = "saved_games";
        if (!std::filesystem::exists(dir)) { std::cout << "Папка saved_games не найдена.\n"; return; }
        std::vector<std::filesystem::path> files;
        for (const auto& entry : std::filesystem::directory_iterator(dir))
            if (entry.is_regular_file() && entry.path().extension() == ".json") files.push_back(entry.path());
        std::sort(files.begin(), files.end());
        if (files.empty()) { std::cout << "Сохранений нет.\n"; return; }
        std::cout << "\nНайденные сохранения:\n";
        for (std::size_t i = 0; i < files.size(); ++i) std::cout << i + 1 << ". " << files[i].filename().string() << '\n';
        int selected = readInt("Номер сохранения (0 — назад): ", 0, 0, static_cast<int>(files.size()));
        if (selected == 0) return;
        try {
            auto state = loadGame(files[static_cast<std::size_t>(selected - 1)]);
            GameSession session(std::move(state.army1), std::move(state.army2), state.round, state.formation);
            std::cout << "Загружен раунд " << session.round << ".\n";
            battleMenu(session);
        } catch (const std::exception& e) { std::cout << "Ошибка загрузки: " << e.what() << '\n'; }
    }
    void settingsMenu() {
        auto& config = ConfigurationManager::instance();
        while (true) {
            std::cout << "\n========== НАСТРОЙКИ ==========\n"
                      << "1. Логирование в damage.log: " << (config.damageLoggingEnabled ? "ВКЛ" : "ВЫКЛ") << '\n'
                      << "2. Звук при смерти: " << (config.deathBeepEnabled ? "ВКЛ" : "ВЫКЛ") << '\n'
                      << "3. Назад\n";
            auto choice = readLine("Ваш выбор: ");
            if (choice == "1") config.damageLoggingEnabled = !config.damageLoggingEnabled;
            else if (choice == "2") config.deathBeepEnabled = !config.deathBeepEnabled;
            else if (choice == "3" || choice.empty()) return;
        }
    }
    static void printArmy(const Army& army, FormationType formation) {
        std::cout << "Армия: " << army.name() << " (живых юнитов: " << army.aliveCount()
                  << ", стоимость: " << army.totalCost() << ")" << (army.defeated() ? " [ПОРАЖЕНИЕ]" : "") << '\n';
        for (std::size_t i = 0; i < army.units().size(); ++i) {
            const auto& u = army.units()[i];
            std::string slot;
            if (formation == FormationType::Bridge) slot = "позиция " + std::to_string(i + 1);
            else if (formation == FormationType::WideBridge) slot = "ряд " + std::to_string((i % 3) + 1) + ", место " + std::to_string((i / 3) + 1);
            else slot = "фронт " + std::to_string(i + 1);
            std::cout << "  #" << i + 1 << " " << std::left << std::setw(16) << u->typeName()
                      << " HP " << std::setw(3) << u->health() << '/' << u->maxHealth()
                      << " АТК " << std::setw(2) << u->attackDamage()
                      << " ЗАЩ " << std::setw(2) << u->defense()
                      << " цена " << std::setw(3) << u->cost() << " [" << slot << ']';
            const auto tags = buffList(u);
            if (!tags.empty()) std::cout << " {" << tags << '}';
            std::cout << '\n';
        }
        std::cout << "  Схема: ";
        if (formation == FormationType::Bridge) {
            for (std::size_t i = 0; i < army.units().size(); ++i) std::cout << (i ? " -> " : "") << '[' << i + 1 << ']';
        } else if (formation == FormationType::WideBridge) {
            std::cout << "3 колонны; индексы распределяются по кругу";
        } else {
            std::cout << "все живые юниты на передовой";
        }
        std::cout << "\n\n";
    }
    static void printRecentEvents(const Battlefield& battlefield) {
        if (battlefield.roundLogs().empty()) { std::cout << "Событий в этом раунде нет.\n"; return; }
        std::cout << "События последнего раунда:\n";
        for (const auto& line : battlefield.roundLogs()) std::cout << "  " << line << '\n';
    }
    static void printFullLog(const Battlefield& battlefield) {
        std::cout << "\n========== ПОЛНЫЙ ЖУРНАЛ БОЯ ==========\n";
        if (battlefield.allLogs().empty()) { std::cout << "Журнал пуст.\n"; return; }
        for (const auto& line : battlefield.allLogs()) std::cout << line << '\n';
    }
    static void printBattleState(const GameSession& session) {
#ifdef _WIN32
        std::system("cls");
#else
        // Keep output scroll-friendly in terminals and automated test runs.
#endif
        std::cout << "\n========== PROJECT WAR — БОЙ ==========\n"
                  << "Раунд: " << session.round << " | Построение: " << formationName(session.formation) << "\n\n";
        printArmy(session.army1, session.formation);
        printArmy(session.army2, session.formation);
        printRecentEvents(*session.battlefield);
    }
    void saveSession(const GameSession& session) {
        std::filesystem::create_directories("saved_games");
        std::string name = readLine("Имя файла сохранения (Enter = автоматически): ");
        if (name.empty()) {
            const auto now = std::chrono::system_clock::now();
            const std::time_t t = std::chrono::system_clock::to_time_t(now);
            std::tm tm{};
#ifdef _WIN32
            localtime_s(&tm, &t);
#else
            localtime_r(&t, &tm);
#endif
            std::ostringstream out; out << "save_" << std::put_time(&tm, "%Y%m%d_%H%M%S"); name = out.str();
        }
        for (char& c : name) if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') c = '_';
        if (name.size() < 5 || name.substr(name.size() - 5) != ".json") name += ".json";
        auto path = std::filesystem::path("saved_games") / name;
        saveGame(path, session.army1, session.army2, session.round, session.formation);
        std::cout << "Игра сохранена: " << path.string() << '\n';
    }
    void changeFormation(GameSession& session) {
        auto value = chooseFormation();
        session.setFormation(value);
        std::cout << "Построение изменено: " << formationName(value) << '\n';
    }
    void battleMenu(GameSession& session) {
        while (true) {
            printBattleState(session);
            if (session.gameOver()) {
                std::cout << "\n========== ИГРА ОКОНЧЕНА ==========\n";
                if (session.battlefield->isDraw()) std::cout << "Ничья: 10 раундов без изменения суммарного HP.\n";
                else if (session.army1.defeated() && session.army2.defeated()) std::cout << "Ничья: обе армии уничтожены.\n";
                else std::cout << "Победила армия: " << (session.army1.defeated() ? session.army2.name() : session.army1.name()) << '\n';
                std::cout << "1. Вернуться в главное меню\n2. Полный журнал\n3. Выйти из игры\n";
                auto endChoice = readLine("Ваш выбор: ");
                if (endChoice == "2") { printFullLog(*session.battlefield); readLine("Enter — продолжить..."); continue; }
                if (endChoice == "3") std::exit(0);
                return;
            }
            std::cout << "\n1. Следующий раунд\n2. Авто-бой до конца\n3. Полный журнал\n4. Сохранить\n"
                      << "5. Сменить построение\n6. Выйти в главное меню\n7. Отменить действие\n8. Повторить действие\n";
            const std::string choice = readLine("Ваш выбор: ");
            if (std::cin.eof()) return;
            try {
                if (choice == "1") session.step();
                else if (choice == "2") {
                    session.remember();
                    while (!session.gameOver()) {
                        ++session.round;
                        session.battlefield->setRound(session.round);
                        session.battlefield->resolveCombat();
                    }
                    std::cout << "Авто-бой завершён.\n";
                    readLine("Enter — продолжить...");
                } else if (choice == "3") { printFullLog(*session.battlefield); readLine("Enter — продолжить..."); }
                else if (choice == "4") { saveSession(session); readLine("Enter — продолжить..."); }
                else if (choice == "5") changeFormation(session);
                else if (choice == "6" || choice == "") return;
                else if (choice == "7") std::cout << (session.undo() ? "Действие отменено.\n" : "Нет действий для отмены.\n");
                else if (choice == "8") std::cout << (session.redo() ? "Действие повторено.\n" : "Нет действий для повтора.\n");
                else std::cout << "Неизвестный пункт меню.\n";
            } catch (const std::exception& e) { std::cout << "Ошибка: " << e.what() << '\n'; }
        }
    }
};

} // namespace war

#ifdef PROJECT_WAR_GUI
#include "qt_gui.hpp"
#endif

int main(int argc, char* argv[]) {
#ifdef PROJECT_WAR_GUI
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("ProjectWar"));
    QCoreApplication::setApplicationName(QStringLiteral("Battle of Kingdoms"));
    war::ProjectWarWindow window;
    window.show();
    return app.exec();
#else
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    (void)argc;
    (void)argv;
    try {
        war::ConsoleGame game;
        game.run();
    } catch (const std::exception& e) {
        std::cerr << "Критическая ошибка: " << e.what() << '\n';
        return 1;
    }
    return 0;
#endif
}
