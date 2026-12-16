#pragma once
#include "units.hpp"

namespace war {

enum class BuffType { Shield, Helm, Horse, Spear };
inline std::string buffName(BuffType type) {
    switch (type) {
        case BuffType::Shield: return "Щит";
        case BuffType::Helm: return "Шлем";
        case BuffType::Horse: return "Конь";
        case BuffType::Spear: return "Копьё";
    }
    return "Бафф";
}

// Decorator base class. A decorated unit delegates health and damage handling
// to the wrapped unit and augments attack/defence values.
class BuffDecorator : public Unit {
public:
    explicit BuffDecorator(std::shared_ptr<Unit> inner)
        : Unit(1, 0, 0, inner ? inner->cost() : 0), inner_(std::move(inner)) {
        if (!inner_) throw std::invalid_argument("Декоратору нужен внутренний юнит");
    }
    int health() const override { return inner_->health(); }
    void setHealth(int value) override { inner_->setHealth(value); }
    int maxHealth() const override { return inner_->maxHealth(); }
    int attackDamage() const override { return inner_->attackDamage() + attackBonus(); }
    int defense() const override { return inner_->defense() + defenseBonus(); }
    int cost() const override { return inner_->cost(); }
    std::string typeName() const override { return inner_->typeName(); }
    std::shared_ptr<Unit> clone() const override { return inner_->clone(); }
    bool canBeCloned() const override { return inner_->canBeCloned(); }
    bool canBeHealed() const override { return inner_->canBeHealed(); }
    void takeDamage(int damage) override { inner_->takeDamage(damage); }
    // Match BuffDecoratorBase in the C# source: actions are forwarded to the
    // wrapped unit; the bonus values are exposed for stats/UI, while Hit itself
    // is delegated instead of being recalculated by the outer decorator.
    void hit(Unit& target) override { inner_->hit(target); }
    Unit* baseUnit() override { return inner_->baseUnit(); }
    const Unit* baseUnit() const override { return inner_->baseUnit(); }
    virtual int attackBonus() const = 0;
    virtual int defenseBonus() const = 0;
    virtual double removeChance() const = 0;
    virtual BuffType buffType() const = 0;
    const std::shared_ptr<Unit>& inner() const { return inner_; }
    std::shared_ptr<Unit> releaseInner() { return std::move(inner_); }
private:
    std::shared_ptr<Unit> inner_;
};

class ShieldBuff final : public BuffDecorator {
public:
    using BuffDecorator::BuffDecorator;
    int attackBonus() const override { return 0; }
    int defenseBonus() const override { return 3; }
    double removeChance() const override { return 0.20; }
    BuffType buffType() const override { return BuffType::Shield; }
};
class HelmBuff final : public BuffDecorator {
public:
    using BuffDecorator::BuffDecorator;
    int attackBonus() const override { return 0; }
    int defenseBonus() const override { return 2; }
    double removeChance() const override { return 0.15; }
    BuffType buffType() const override { return BuffType::Helm; }
};
class HorseBuff final : public BuffDecorator {
public:
    using BuffDecorator::BuffDecorator;
    int attackBonus() const override { return 2; }
    int defenseBonus() const override { return 1; }
    double removeChance() const override { return 0.25; }
    BuffType buffType() const override { return BuffType::Horse; }
};
class SpearBuff final : public BuffDecorator {
public:
    using BuffDecorator::BuffDecorator;
    int attackBonus() const override { return 3; }
    int defenseBonus() const override { return 0; }
    double removeChance() const override { return 0.10; }
    BuffType buffType() const override { return BuffType::Spear; }
};


std::shared_ptr<Unit> makeBuff(BuffType type, std::shared_ptr<Unit> unit);
std::vector<BuffType> getBuffTypes(const std::shared_ptr<Unit>& unit);
bool hasBuff(const std::shared_ptr<Unit>& unit, BuffType type);
std::string buffList(const std::shared_ptr<Unit>& unit);

} // namespace war
