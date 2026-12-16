#include "army_unit_abstract_factory.hpp"
#include "gulyay_gorod_adapter.hpp"

namespace war {

std::string BalancedArmyFactory::doctrineName() const { return "Сбалансированная"; }
std::shared_ptr<Unit> BalancedArmyFactory::createLightInfantry() const { return std::make_shared<LightInfantry>(); }
std::shared_ptr<Unit> BalancedArmyFactory::createHeavyInfantry() const { return std::make_shared<HeavyInfantry>(); }
std::shared_ptr<Unit> BalancedArmyFactory::createArcher() const { return std::make_shared<Archer>(25, 10); }
std::shared_ptr<Unit> BalancedArmyFactory::createHealer() const { return std::make_shared<Healer>(10, 1); }
std::shared_ptr<Unit> BalancedArmyFactory::createWizard() const { return std::make_shared<Wizard>(10); }
std::shared_ptr<Unit> BalancedArmyFactory::createGulyayGorod() const { return std::make_shared<GulyayGorodAdapter>(); }

std::string DefensiveArmyFactory::doctrineName() const { return "Оборонительная"; }
std::shared_ptr<Unit> DefensiveArmyFactory::createLightInfantry() const { return std::make_shared<LightInfantry>(); }
std::shared_ptr<Unit> DefensiveArmyFactory::createHeavyInfantry() const { return std::make_shared<HeavyInfantry>(); }
std::shared_ptr<Unit> DefensiveArmyFactory::createArcher() const { return std::make_shared<Archer>(30, 12); }
std::shared_ptr<Unit> DefensiveArmyFactory::createHealer() const { return std::make_shared<Healer>(12, 1); }
std::shared_ptr<Unit> DefensiveArmyFactory::createWizard() const { return std::make_shared<Wizard>(15); }
std::shared_ptr<Unit> DefensiveArmyFactory::createGulyayGorod() const { return std::make_shared<GulyayGorodAdapter>(); }

Army ArmyComposer::createRandomArmy(int budget, const std::string& name,
                                    std::mt19937& rng,
                                    const IArmyUnitFamilyFactory& factory) {
    if (budget <= 0) throw std::invalid_argument("Бюджет должен быть положительным");

    struct Candidate {
        int cost;
        std::function<std::shared_ptr<Unit>()> create;
    };
    const std::vector<Candidate> candidates{
        {25, [&factory] { return factory.createLightInfantry(); }},
        {50, [&factory] { return factory.createHeavyInfantry(); }},
        {40, [&factory] { return factory.createArcher(); }},
        {60, [&factory] { return factory.createHealer(); }},
        {60, [&factory] { return factory.createWizard(); }},
        {50, [&factory] { return factory.createGulyayGorod(); }}
    };

    Army army(name);
    int remaining = budget;
    while (true) {
        std::vector<std::size_t> affordable;
        for (std::size_t i = 0; i < candidates.size(); ++i) {
            if (candidates[i].cost <= remaining) affordable.push_back(i);
        }
        if (affordable.empty()) break;
        std::uniform_int_distribution<std::size_t> pick(0, affordable.size() - 1);
        const Candidate& selected = candidates[affordable[pick(rng)]];
        auto unit = selected.create();
        if (!unit) throw std::runtime_error("Фабрика армии вернула пустого юнита");
        if (unit->cost() > remaining) {
            throw std::logic_error("Цена продукта фабрики не совпадает с заявленной ценой");
        }
        remaining -= unit->cost();
        army.add(std::move(unit));
    }
    return army;
}

} // namespace war
