#pragma once
#include "battlefield.hpp"
#include "game_memento.hpp"
#include "save_system.hpp"

namespace war {

class GameSession {
public:
    Army army1;
    Army army2;
    int round{0};
    FormationType formation{FormationType::Bridge};
    std::unique_ptr<Battlefield> battlefield;

    GameSession(Army a, Army b, int startRound = 0,
                FormationType f = FormationType::Bridge);
    void resetBattlefield();
    bool gameOver() const;
    void remember();
    bool undo();
    bool redo();
    void restore(SavedGame state);
    void step();
    void setFormation(FormationType value);

private:
    GameHistory history_;
};

} // namespace war
