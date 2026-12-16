#include "save_system.hpp"
#include "buff_decorator.hpp"
#include "json.hpp"
#include "unit_factory.hpp"

namespace war {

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
            << ", \"Cost\": " << u->cost();
        const Unit* base = u->baseUnit();
        if (const auto* archer = dynamic_cast<const Archer*>(base)) {
            out << ", \"SpecialPower\": " << archer->power()
                << ", \"AbilityRange\": " << archer->range();
        } else if (const auto* healer = dynamic_cast<const Healer*>(base)) {
            out << ", \"SpecialPower\": " << healer->power()
                << ", \"AbilityRange\": " << healer->range();
        } else if (const auto* wizard = dynamic_cast<const Wizard*>(base)) {
            out << ", \"SpecialPower\": " << wizard->cloneChance()
                << ", \"AbilityRange\": " << wizard->range();
        }
        out << ", \"Type\": \"" << u->typeName() << "\", \"IsAlive\": " << (u->health() > 0 ? "true" : "false")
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
        const int specialPower = getInt(row, "SpecialPower", -1);
        const int abilityRange = getInt(row, "AbilityRange", -1);
        auto unit = UnitFactory::createConfigured(type, specialPower, abilityRange);
        unit->restoreHealth(health);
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

} // namespace war
