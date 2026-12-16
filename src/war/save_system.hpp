#pragma once
#include "army.hpp"
#include "formation.hpp"

namespace war {

// Save/load. The field names match the original C# JSON format, so existing
// project_war saved_games/*.json files can be opened by this version.
// -----------------------------------------------------------------------------
struct SavedGame {
    Army army1;
    Army army2;
    int round{0};
    FormationType formation{FormationType::Bridge};
};

std::string serializeArmy(const Army& army);
std::string serializeGame(const Army& a, const Army& b, int round, FormationType formation);
SavedGame deserializeGame(const std::string& text);
void saveGame(const std::filesystem::path& path, const Army& a, const Army& b,
              int round, FormationType formation);
SavedGame loadGame(const std::filesystem::path& path);

} // namespace war
