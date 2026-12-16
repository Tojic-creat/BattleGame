#pragma once
#include "common.hpp"

namespace war {

// Domain model: units, inheritance and virtual dispatch.
// -----------------------------------------------------------------------------
class Unit {
public:
    Unit(int maxHealth, int attack, int defense, int cost)
        : health_(maxHealth), maxHealth_(maxHealth), attack_(attack), defense_(defense), cost_(cost) {}
    virtual ~Unit() = default;

    virtual int health() const { return health_; }
    virtual void setHealth(int value) { health_ = std::clamp(value, 0, maxHealth_); }
    virtual int maxHealth() const { return maxHealth_; }
    virtual int attackDamage() const { return attack_; }
    virtual int defense() const { return defense_; }
    virtual int cost() const { return cost_; }
    virtual std::string typeName() const = 0;
    virtual std::shared_ptr<Unit> clone() const { return nullptr; }
    virtual bool canBeCloned() const { return false; }
    virtual bool canBeHealed() const { return false; }
    virtual void takeDamage(int damage) {
        if (damage <= 0 || health() <= 0) return;
        const int actual = std::max(0, damage - defense());
        setHealth(std::max(0, health() - actual));
    }
    virtual void hit(Unit& target) {
        if (health() > 0 && target.health() > 0 && attackDamage() > 0)
            target.takeDamage(attackDamage());
    }
    virtual Unit* baseUnit() { return this; }
    virtual const Unit* baseUnit() const { return this; }

protected:
    int health_;
    int maxHealth_;
    int attack_;
    int defense_;
    int cost_;
};

class LightInfantry final : public Unit {
public:
    LightInfantry() : Unit(60, 15, 5, 25) {}
    std::string typeName() const override { return "LightInfantry"; }
    std::shared_ptr<Unit> clone() const override {
        auto copy = std::make_shared<LightInfantry>(); copy->setHealth(health()); return copy;
    }
    bool canBeCloned() const override { return true; }
    bool canBeHealed() const override { return true; }
    void hit(Unit& target) override;
};

class HeavyInfantry final : public Unit {
public:
    HeavyInfantry() : Unit(120, 25, 15, 50) {}
    std::string typeName() const override { return "HeavyInfantry"; }
};

// A light infantryman deals the same damage to heavy infantry as to a regular
// light infantryman. Heavy armour must not turn this particular attack into a
// one-point chip (or zero); use the regular infantry defence as the baseline.
inline void LightInfantry::hit(Unit& target) {
    if (health() <= 0 || target.health() <= 0 || attackDamage() <= 0) return;

    if (dynamic_cast<HeavyInfantry*>(target.baseUnit()) != nullptr) {
        const int regularInfantryDefence = LightInfantry().defense(); // 5
        const int damage = std::max(0, attackDamage() - regularInfantryDefence);
        target.setHealth(target.health() - damage);
        return;
    }

    target.takeDamage(attackDamage());
}

class Archer final : public Unit {
public:
    explicit Archer(int power = 25, int range = 10) : Unit(50, 10, 3, 40), power_(power), range_(range) {}
    std::string typeName() const override { return "Archer"; }
    int power() const { return power_; }
    int range() const { return range_; }
    std::shared_ptr<Unit> clone() const override {
        auto copy = std::make_shared<Archer>(power_, range_); copy->setHealth(health()); return copy;
    }
    bool canBeCloned() const override { return true; }
    bool canBeHealed() const override { return true; }
private:
    int power_;
    int range_;
};

class Healer final : public Unit {
public:
    Healer(int power = 10, int range = 1) : Unit(60, 4, 5, 60), power_(power), range_(range) {}
    std::string typeName() const override { return "Healer"; }
    int power() const { return power_; }
    int range() const { return range_; }
    bool canBeHealed() const override { return true; }
private:
    int power_;
    int range_;
};

class Wizard final : public Unit {
public:
    explicit Wizard(int cloneChance = 10) : Unit(50, 7, 4, 60), cloneChance_(cloneChance), range_(1) {}
    std::string typeName() const override { return "Wizard"; }
    int cloneChance() const { return cloneChance_; }
    int range() const { return range_; }
    bool canBeHealed() const override { return true; }
private:
    int cloneChance_;
    int range_;
};

// The original C# adapter delegates this object to MedievalRussia.dll.
// That DLL's implementation is not included as source, so the C++ class uses
// the public adapter contract: 200 HP, 10 defence, 0 attack, cost 50.
class GulyayGorod final : public Unit {
public:
    GulyayGorod() : Unit(200, 0, 10, 50) {}
    std::string typeName() const override { return "GulyayGorod"; }
    // Match the C# adapter: it exposes a read-only Health property. The
    // original setter intentionally does nothing, while TakeDamage delegates
    // directly to MedievalRussia.dll. The exact DLL formula is unavailable;
    // this port uses the common Unit defence formula as its best approximation.
    void setHealth(int) override {}
    void takeDamage(int damage) override {
        if (damage <= 0 || health_ <= 0) return;
        const int actual = std::max(0, damage - defense());
        health_ = std::max(0, health_ - actual);
    }
    void hit(Unit&) override {} // defensive structure does not attack
};


} // namespace war
