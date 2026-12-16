#include "formation.hpp"

namespace war {

std::string formationName(FormationType type) {
    switch (type) {
        case FormationType::Bridge: return "Узкий мост";
        case FormationType::WideBridge: return "Широкий мост (3 бойца)";
        case FormationType::Wall: return "Стенка на стенку";
    }
    return "Узкий мост";
}

std::string formationCode(FormationType type) {
    switch (type) {
        case FormationType::Bridge: return "BridgeFormation";
        case FormationType::WideBridge: return "WideBridgeFormation";
        case FormationType::Wall: return "WallFormation";
    }
    return "BridgeFormation";
}

FormationType parseFormation(const std::string& value) {
    if (value == "WideBridgeFormation" || value == "Широкий мост (3 бойца)") return FormationType::WideBridge;
    if (value == "WallFormation" || value == "Стенка на стенку") return FormationType::Wall;
    return FormationType::Bridge;
}

} // namespace war
