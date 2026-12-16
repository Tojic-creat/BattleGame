#include "unit_factory.hpp"
#include "factory_method.hpp"
#include "army_unit_abstract_factory.hpp"

namespace war {

std::shared_ptr<Unit> UnitFactory::create(const std::string& type) {
    std::unique_ptr<UnitCreator> creator;
    if (type == "LightInfantry") creator = std::make_unique<LightInfantryCreator>();
    else if (type == "HeavyInfantry") creator = std::make_unique<HeavyInfantryCreator>();
    else if (type == "Archer") creator = std::make_unique<ArcherCreator>();
    else if (type == "Healer") creator = std::make_unique<HealerCreator>();
    else if (type == "Wizard") creator = std::make_unique<WizardCreator>();
    else if (type == "GulyayGorod") creator = std::make_unique<GulyayGorodCreator>();
    else throw std::invalid_argument("Неизвестный тип юнита: " + type);
    return creator->create();
}

std::shared_ptr<Unit> UnitFactory::createConfigured(const std::string& type,
                                                     int specialPower,
                                                     int abilityRange) {
    if (type == "Archer") {
        return ArcherCreator(specialPower > 0 ? specialPower : 25,
                             abilityRange > 0 ? abilityRange : 10).create();
    }
    if (type == "Healer") {
        return HealerCreator(specialPower > 0 ? specialPower : 10,
                             abilityRange > 0 ? abilityRange : 1).create();
    }
    if (type == "Wizard") {
        return WizardCreator(specialPower > 0 ? specialPower : 10).create();
    }
    return create(type);
}

std::vector<std::string> UnitFactory::supportedTypes() {
    return {"LightInfantry", "HeavyInfantry", "Archer", "Healer", "Wizard", "GulyayGorod"};
}

Army UnitFactory::randomArmy(int budget, const std::string& name, std::mt19937& rng) {
    const BalancedArmyFactory defaultFamily;
    return ArmyComposer::createRandomArmy(budget, name, rng, defaultFamily);
}

Army UnitFactory::randomArmy(int budget, const std::string& name, std::mt19937& rng,
                             const IArmyUnitFamilyFactory& familyFactory) {
    return ArmyComposer::createRandomArmy(budget, name, rng, familyFactory);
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
