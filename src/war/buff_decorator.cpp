#include "buff_decorator.hpp"

namespace war {

std::shared_ptr<Unit> makeBuff(BuffType type, std::shared_ptr<Unit> unit) {
    switch (type) {
        case BuffType::Shield: return std::make_shared<ShieldBuff>(std::move(unit));
        case BuffType::Helm: return std::make_shared<HelmBuff>(std::move(unit));
        case BuffType::Horse: return std::make_shared<HorseBuff>(std::move(unit));
        case BuffType::Spear: return std::make_shared<SpearBuff>(std::move(unit));
    }
    return unit;
}

std::vector<BuffType> getBuffTypes(const std::shared_ptr<Unit>& unit) {
    std::vector<BuffType> result;
    auto current = unit;
    while (auto decorator = std::dynamic_pointer_cast<BuffDecorator>(current)) {
        result.push_back(decorator->buffType());
        current = decorator->inner();
    }
    return result;
}

bool hasBuff(const std::shared_ptr<Unit>& unit, BuffType type) {
    const auto buffs = getBuffTypes(unit);
    return std::find(buffs.begin(), buffs.end(), type) != buffs.end();
}

std::string buffList(const std::shared_ptr<Unit>& unit) {
    const auto buffs = getBuffTypes(unit);
    if (buffs.empty()) return {};
    std::ostringstream out;
    for (std::size_t i = 0; i < buffs.size(); ++i) {
        if (i) out << ", ";
        out << buffName(buffs[i]);
    }
    return out.str();
}

// -----------------------------------------------------------------------------

} // namespace war
