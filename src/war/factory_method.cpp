#include "factory_method.hpp"

namespace war {

std::string LightInfantryCreator::productType() const { return "LightInfantry"; }
std::shared_ptr<Unit> LightInfantryCreator::createUnit() const {
    return std::make_shared<LightInfantry>();
}

std::string HeavyInfantryCreator::productType() const { return "HeavyInfantry"; }
std::shared_ptr<Unit> HeavyInfantryCreator::createUnit() const {
    return std::make_shared<HeavyInfantry>();
}

ArcherCreator::ArcherCreator(int power, int range) : power_(power), range_(range) {}
std::string ArcherCreator::productType() const { return "Archer"; }
std::shared_ptr<Unit> ArcherCreator::createUnit() const {
    return std::make_shared<Archer>(power_, range_);
}

HealerCreator::HealerCreator(int power, int range) : power_(power), range_(range) {}
std::string HealerCreator::productType() const { return "Healer"; }
std::shared_ptr<Unit> HealerCreator::createUnit() const {
    return std::make_shared<Healer>(power_, range_);
}

WizardCreator::WizardCreator(int cloneChance) : cloneChance_(cloneChance) {}
std::string WizardCreator::productType() const { return "Wizard"; }
std::shared_ptr<Unit> WizardCreator::createUnit() const {
    return std::make_shared<Wizard>(cloneChance_);
}

std::string GulyayGorodCreator::productType() const { return "GulyayGorod"; }
std::shared_ptr<Unit> GulyayGorodCreator::createUnit() const {
    return std::make_shared<GulyayGorodAdapter>();
}

} // namespace war
