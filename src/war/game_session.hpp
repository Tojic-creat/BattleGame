#pragma once
#include "battlefield.hpp"
#include "game_memento.hpp"
#include "save_system.hpp"
#include "game_observer.hpp"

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
    void addObserver(IGameObserver* observer);
    void removeObserver(IGameObserver* observer);

private:
    GameHistory history_;
    std::vector<IGameObserver*> observers_;
    void notifyObservers(const GameEvent& event);
};

} // namespace war
