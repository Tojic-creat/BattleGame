#include "unit_factory.hpp"

namespace war {

std::shared_ptr<Unit> UnitFactory::create(const std::string& type) {
    if (type == "LightInfantry") return std::make_shared<LightInfantry>();
    if (type == "HeavyInfantry") return std::make_shared<HeavyInfantry>();
    if (type == "Archer") return std::make_shared<Archer>();
    if (type == "Healer") return std::make_shared<Healer>();
    if (type == "Wizard") return std::make_shared<Wizard>();
    if (type == "GulyayGorod") return std::make_shared<GulyayGorod>();
    throw std::invalid_argument("Неизвестный тип юнита: " + type);
}

std::vector<std::string> UnitFactory::supportedTypes() {
    return {"LightInfantry", "HeavyInfantry", "Archer", "Healer", "Wizard", "GulyayGorod"};
}

Army UnitFactory::randomArmy(int budget, const std::string& name, std::mt19937& rng) {
    if (budget <= 0) throw std::invalid_argument("Бюджет должен быть положительным");
    Army army(name);
    int remaining = budget;
    const std::array<std::pair<std::string, int>, 6> units{{
        {"LightInfantry", 25}, {"HeavyInfantry", 50}, {"Archer", 40},
        {"Healer", 60}, {"Wizard", 60}, {"GulyayGorod", 50}
    }};
    while (true) {
        std::vector<std::string> affordable;
        for (const auto& [type, cost] : units)
            if (cost <= remaining) affordable.push_back(type);
        if (affordable.empty()) break;
        std::uniform_int_distribution<std::size_t> pick(0, affordable.size() - 1);
        auto unit = create(affordable[pick(rng)]);
        remaining -= unit->cost();
        army.add(std::move(unit));
    }
    return army;
}

Army UnitFactory::manualArmy(int budget, const std::string& name,
                             const std::map<std::string, int>& counts) {
    if (budget <= 0) throw std::invalid_argument("Бюджет должен быть положительным");
    Army army(name);
    int spent = 0;
    for (const std::string& type : supportedTypes()) {
        auto found = counts.find(type);
        if (found == counts.end()) continue;
        const int count = found->second;
        if (count < 0) throw std::invalid_argument("Количество юнитов не может быть отрицательным");
        for (int i = 0; i < count; ++i) {
            auto unit = create(type);
            spent += unit->cost();
            if (spent > budget)
                throw std::invalid_argument("Стоимость армии превышает бюджет " + std::to_string(budget));
            army.add(std::move(unit));
        }
    }
    return army;
}

} // namespace war
