#pragma once

#include "units.hpp"
#include "gulyay_gorod_adapter.hpp"

namespace war {

// Factory Method: the base creator declares a factory operation, while each
// concrete creator selects and constructs one concrete Unit implementation.
class UnitCreator {
public:
    virtual ~UnitCreator() = default;
    std::shared_ptr<Unit> create() const { return createUnit(); }
    virtual std::string productType() const = 0;

protected:
    virtual std::shared_ptr<Unit> createUnit() const = 0;
};

class LightInfantryCreator final : public UnitCreator {
public:
    std::string productType() const override;
protected:
    std::shared_ptr<Unit> createUnit() const override;
};

class HeavyInfantryCreator final : public UnitCreator {
public:
    std::string productType() const override;
protected:
    std::shared_ptr<Unit> createUnit() const override;
};

class ArcherCreator final : public UnitCreator {
public:
    explicit ArcherCreator(int power = 25, int range = 10);
    std::string productType() const override;
protected:
    std::shared_ptr<Unit> createUnit() const override;
private:
    int power_;
    int range_;
};

class HealerCreator final : public UnitCreator {
public:
    explicit HealerCreator(int power = 10, int range = 1);
    std::string productType() const override;
protected:
    std::shared_ptr<Unit> createUnit() const override;
private:
    int power_;
    int range_;
};

class WizardCreator final : public UnitCreator {
public:
    explicit WizardCreator(int cloneChance = 10);
    std::string productType() const override;
protected:
    std::shared_ptr<Unit> createUnit() const override;
private:
    int cloneChance_;
};

class GulyayGorodCreator final : public UnitCreator {
public:
    std::string productType() const override;
protected:
    std::shared_ptr<Unit> createUnit() const override;
};

} // namespace war
