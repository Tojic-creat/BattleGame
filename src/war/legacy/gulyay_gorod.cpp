#include "gulyay_gorod.hpp"

namespace war::legacy {

GulyayGorodModule::GulyayGorodModule(int initialHealth)
    : hitPoints_(std::clamp(initialHealth, 0, MaxHealth)) {}

int GulyayGorodModule::getHitPoints() const noexcept { return hitPoints_; }
int GulyayGorodModule::getMaximumHitPoints() const noexcept { return MaxHealth; }
int GulyayGorodModule::getAttackPower() const noexcept { return AttackPower; }
int GulyayGorodModule::getArmourValue() const noexcept { return Armour; }
int GulyayGorodModule::getPurchaseCost() const noexcept { return PurchaseCost; }

void GulyayGorodModule::receiveImpact(int rawDamage) noexcept {
    if (rawDamage <= 0 || hitPoints_ <= 0) return;
    const int effectiveDamage = std::max(0, rawDamage - Armour);
    hitPoints_ = std::max(0, hitPoints_ - effectiveDamage);
}

void GulyayGorodModule::restoreHitPoints(int value) noexcept {
    hitPoints_ = std::clamp(value, 0, MaxHealth);
}

} // namespace war::legacy
