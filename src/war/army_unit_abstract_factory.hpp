#pragma once

#include "army.hpp"

namespace war {

// Abstract Factory creates a compatible family of unit products for an army
// doctrine. Every concrete factory supplies the complete product family.
class IArmyUnitFamilyFactory {
public:
    virtual ~IArmyUnitFamilyFactory() = default;
    virtual std::string doctrineName() const = 0;
    virtual std::shared_ptr<Unit> createLightInfantry() const = 0;
    virtual std::shared_ptr<Unit> createHeavyInfantry() const = 0;
    virtual std::shared_ptr<Unit> createArcher() const = 0;
    virtual std::shared_ptr<Unit> createHealer() const = 0;
    virtual std::shared_ptr<Unit> createWizard() const = 0;
    virtual std::shared_ptr<Unit> createGulyayGorod() const = 0;
};

class BalancedArmyFactory final : public IArmyUnitFamilyFactory {
public:
    std::string doctrineName() const override;
    std::shared_ptr<Unit> createLightInfantry() const override;
    std::shared_ptr<Unit> createHeavyInfantry() const override;
    std::shared_ptr<Unit> createArcher() const override;
    std::shared_ptr<Unit> createHealer() const override;
    std::shared_ptr<Unit> createWizard() const override;
    std::shared_ptr<Unit> createGulyayGorod() const override;
};

class DefensiveArmyFactory final : public IArmyUnitFamilyFactory {
public:
    std::string doctrineName() const override;
    std::shared_ptr<Unit> createLightInfantry() const override;
    std::shared_ptr<Unit> createHeavyInfantry() const override;
    std::shared_ptr<Unit> createArcher() const override;
    std::shared_ptr<Unit> createHealer() const override;
    std::shared_ptr<Unit> createWizard() const override;
    std::shared_ptr<Unit> createGulyayGorod() const override;
};

class ArmyComposer {
public:
    static Army createRandomArmy(int budget, const std::string& name,
                                 std::mt19937& rng,
                                 const IArmyUnitFamilyFactory& factory);
};

} // namespace war
