#pragma once
#include "common.hpp"

namespace war {

class ConfigurationManager {
public:
    static ConfigurationManager& instance();

    bool damageLoggingEnabled{true};
    bool deathBeepEnabled{true};
    // Optional path to a user-provided WAV file (stored as UTF-8).
    std::string deathSoundPath;

private:
    ConfigurationManager() = default;
};

void playDeathSound(bool preview = false);

} // namespace war
