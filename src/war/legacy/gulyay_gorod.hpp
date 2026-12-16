#pragma once

#include "../common.hpp"

namespace war::legacy {

// Stand-alone legacy component representing the separately maintained
// Gulyay-Gorod module. Its API intentionally differs from Unit's API.
// The historical MedievalRussia.dll source was not included in the supplied
// project archive; these defaults preserve the documented public contract.
class GulyayGorodModule {
public:
    static constexpr int MaxHealth = 200;
    static constexpr int AttackPower = 0;
    static constexpr int Armour = 10;
    static constexpr int PurchaseCost = 50;

    explicit GulyayGorodModule(int initialHealth = MaxHealth);

    int getHitPoints() const noexcept;
    int getMaximumHitPoints() const noexcept;
    int getAttackPower() const noexcept;
    int getArmourValue() const noexcept;
    int getPurchaseCost() const noexcept;

    void receiveImpact(int rawDamage) noexcept;
    void restoreHitPoints(int value) noexcept;

private:
    int hitPoints_{MaxHealth};
};

} // namespace war::legacy
