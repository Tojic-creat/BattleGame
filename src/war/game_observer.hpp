#pragma once

#include "common.hpp"

namespace war {

enum class GameEventType {
    RoundAdvanced,
    StateRestored,
    FormationChanged,
    BattleFinished
};

struct GameEvent {
    GameEventType type{GameEventType::RoundAdvanced};
    int round{0};
    std::string message;
};

// Observer interface for UI, logging, statistics, and future notifications.
class IGameObserver {
public:
    virtual ~IGameObserver() = default;
    virtual void onGameEvent(const GameEvent& event) = 0;
};

} // namespace war
