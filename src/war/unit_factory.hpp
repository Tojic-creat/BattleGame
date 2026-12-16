#pragma once
#include "army.hpp"

namespace war {

class UnitFactory {
public:
    static std::shared_ptr<Unit> create(const std::string& type);
    static std::vector<std::string> supportedTypes();
    static Army randomArmy(int budget, const std::string& name, std::mt19937& rng);
    static Army manualArmy(int budget, const std::string& name,
                           const std::map<std::string, int>& counts);
};

} // namespace war
