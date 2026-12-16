#pragma once

#include "legacy/gulyay_gorod.hpp"
#include "units.hpp"

namespace war {

// Adapter: converts the legacy GulyayGorodModule API into the Unit interface
// understood by armies, battle logic, save/load, and the GUI.
class GulyayGorodAdapter final : public Unit {
public:
    GulyayGorodAdapter();
    explicit GulyayGorodAdapter(std::shared_ptr<legacy::GulyayGorodModule> module);

    int health() const override;
    void setHealth(int value) override;
    void restoreHealth(int value) override;
    int maxHealth() const override;
    int attackDamage() const override;
    int defense() const override;
    int cost() const override;
    std::string typeName() const override;
    void takeDamage(int damage) override;
    void hit(Unit& target) override;

    const std::shared_ptr<legacy::GulyayGorodModule>& adaptee() const noexcept;

private:
    std::shared_ptr<legacy::GulyayGorodModule> adaptee_;
};

// Keep the old public type name so existing game and test code remains clear.
using GulyayGorod = GulyayGorodAdapter;

} // namespace war
