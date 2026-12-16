#pragma once

#include "units.hpp"

namespace war {

// Prototype registry: stores example objects for the unit types that Wizards
// are permitted to duplicate. The actual live target acts as the concrete
// prototype when cloning, preserving custom Archer parameters as well as HP.
class UnitPrototypeRegistry {
public:
    UnitPrototypeRegistry();

    void registerPrototype(const std::shared_ptr<Unit>& prototype);
    bool supports(const std::string& typeName) const;
    std::shared_ptr<Unit> createClone(const Unit& sourcePrototype,
                                      int currentHealth) const;

private:
    std::unordered_map<std::string, std::shared_ptr<Unit>> prototypes_;
};

} // namespace war
