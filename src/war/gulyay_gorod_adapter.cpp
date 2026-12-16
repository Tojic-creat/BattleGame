#include "gulyay_gorod_adapter.hpp"

namespace war {

GulyayGorodAdapter::GulyayGorodAdapter()
    : GulyayGorodAdapter(std::make_shared<legacy::GulyayGorodModule>()) {}

GulyayGorodAdapter::GulyayGorodAdapter(
    std::shared_ptr<legacy::GulyayGorodModule> module)
    : Unit(legacy::GulyayGorodModule::MaxHealth,
           legacy::GulyayGorodModule::AttackPower,
           legacy::GulyayGorodModule::Armour,
           legacy::GulyayGorodModule::PurchaseCost),
      adaptee_(std::move(module)) {
    if (!adaptee_) {
        throw std::invalid_argument("Адаптеру Гуляй-города нужен внешний модуль");
    }
}

int GulyayGorodAdapter::health() const { return adaptee_->getHitPoints(); }
void GulyayGorodAdapter::setHealth(int) {
    // Preserve the original read-only Unit-facing contract. Save/load uses
    // restoreHealth(), which is deliberately a separate persistence operation.
}
void GulyayGorodAdapter::restoreHealth(int value) { adaptee_->restoreHitPoints(value); }
int GulyayGorodAdapter::maxHealth() const { return adaptee_->getMaximumHitPoints(); }
int GulyayGorodAdapter::attackDamage() const { return adaptee_->getAttackPower(); }
int GulyayGorodAdapter::defense() const { return adaptee_->getArmourValue(); }
int GulyayGorodAdapter::cost() const { return adaptee_->getPurchaseCost(); }
std::string GulyayGorodAdapter::typeName() const { return "GulyayGorod"; }
void GulyayGorodAdapter::takeDamage(int damage) { adaptee_->receiveImpact(damage); }
void GulyayGorodAdapter::hit(Unit&) {
    // Gulyay-Gorod is a defensive structure and does not attack.
}
const std::shared_ptr<legacy::GulyayGorodModule>&
GulyayGorodAdapter::adaptee() const noexcept { return adaptee_; }

} // namespace war
