#include "configuration_manager.hpp"

namespace war {

ConfigurationManager& ConfigurationManager::instance() {
    static ConfigurationManager value;
    return value;
}

void playDeathSound(bool preview) {
    auto& config = ConfigurationManager::instance();
    if (!config.deathBeepEnabled && !preview) return;
#ifdef _WIN32
#ifdef PROJECT_WAR_GUI
    if (!config.deathSoundPath.empty()) {
        try {
            const std::filesystem::path soundPath = std::filesystem::u8path(config.deathSoundPath);
            if (PlaySoundW(soundPath.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT)) return;
        } catch (...) {
            // Fall through to the system sound if the selected path is invalid.
        }
    }
    MessageBeep(MB_ICONEXCLAMATION);
#else
    std::cout << '\a' << std::flush;
#endif
#else
    std::cout << '\a' << std::flush;
#endif
}

} // namespace war
