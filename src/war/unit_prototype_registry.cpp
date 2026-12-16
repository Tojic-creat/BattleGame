#include "unit_prototype_registry.hpp"

namespace war {

UnitPrototypeRegistry::UnitPrototypeRegistry() {
    registerPrototype(std::make_shared<LightInfantry>());
    registerPrototype(std::make_shared<Archer>());
}

void UnitPrototypeRegistry::registerPrototype(const std::shared_ptr<Unit>& prototype) {
    if (!prototype) throw std::invalid_argument("Нельзя зарегистрировать пустой прототип");
    if (!prototype->canBeCloned()) {
        throw std::invalid_argument("Юнит типа " + prototype->typeName() + " не поддерживает клонирование");
    }
    prototypes_[prototype->typeName()] = prototype;
}

bool UnitPrototypeRegistry::supports(const std::string& typeName) const {
    return prototypes_.find(typeName) != prototypes_.end();
}

std::shared_ptr<Unit> UnitPrototypeRegistry::createClone(
    const Unit& sourcePrototype, int currentHealth) const {
    const auto it = prototypes_.find(sourcePrototype.typeName());
    if (it == prototypes_.end() || !sourcePrototype.canBeCloned()) return nullptr;

    // Clone the live object, not just the default registry sample: this keeps
    // custom values (for example an Archer's power/range) and exact HP intact.
    auto copy = sourcePrototype.clone();
    if (copy) copy->setHealth(currentHealth);
    return copy;
}

} // namespace war
