#pragma once

#include "army.hpp"

namespace war {

class IArmyUnitFamilyFactory;

// Public creation facade. Individual products are built by Factory Method
// creators; random army families are delegated to Abstract Factory.
class UnitFactory {
public:
    static std::shared_ptr<Unit> create(const std::string& type);
    static std::shared_ptr<Unit> createConfigured(const std::string& type,
                                                  int specialPower,
                                                  int abilityRange);
    static std::vector<std::string> supportedTypes();
    static Army randomArmy(int budget, const std::string& name, std::mt19937& rng);
    static Army randomArmy(int budget, const std::string& name, std::mt19937& rng,
                           const IArmyUnitFamilyFactory& familyFactory);
    static Army manualArmy(int budget, const std::string& name,
                           const std::map<std::string, int>& counts);
};

} // namespace war
