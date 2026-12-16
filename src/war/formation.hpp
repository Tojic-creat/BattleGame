#pragma once
#include "common.hpp"

namespace war {

enum class FormationType { Bridge, WideBridge, Wall };
std::string formationName(FormationType type);
std::string formationCode(FormationType type);
FormationType parseFormation(const std::string& value);

} // namespace war
