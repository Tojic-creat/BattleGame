#include "game_session.hpp"

namespace war {

GameSession::GameSession(Army a, Army b, int startRound, FormationType f)
    : army1(std::move(a)), army2(std::move(b)), round(startRound), formation(f) {
    resetBattlefield();
}

void GameSession::resetBattlefield() {
    battlefield = std::make_unique<Battlefield>(army1, army2, formation);
    battlefield->setRound(round);
}

bool GameSession::gameOver() const {
    return army1.defeated() || army2.defeated() || (battlefield && battlefield->isDraw());
}

void GameSession::remember() {
    history_.remember(serializeGame(army1, army2, round, formation));
}

bool GameSession::undo() {
    auto previous = history_.undo(serializeGame(army1, army2, round, formation));
    if (!previous) return false;
    restore(deserializeGame(*previous));
    return true;
}

bool GameSession::redo() {
    auto next = history_.redo(serializeGame(army1, army2, round, formation));
    if (!next) return false;
    restore(deserializeGame(*next));
    return true;
}

void GameSession::restore(SavedGame state) {
    army1 = std::move(state.army1);
    army2 = std::move(state.army2);
    round = state.round;
    formation = state.formation;
    resetBattlefield();
    notifyObservers({GameEventType::StateRestored, round, "Состояние восстановлено"});
}

void GameSession::step() {
    if (gameOver()) return;
    remember();
    ++round;
    battlefield->setRound(round);
    battlefield->resolveCombat();
    notifyObservers({gameOver() ? GameEventType::BattleFinished : GameEventType::RoundAdvanced,
                     round, gameOver() ? "Сражение завершено" : "Завершён игровой раунд"});
}

void GameSession::setFormation(FormationType value) {
    remember();
    formation = value;
    battlefield->setFormation(value);
    notifyObservers({GameEventType::FormationChanged, round, "Изменено построение: " + formationName(value)});
}

void GameSession::addObserver(IGameObserver* observer) {
    if (!observer) return;
    if (std::find(observers_.begin(), observers_.end(), observer) == observers_.end())
        observers_.push_back(observer);
}

void GameSession::removeObserver(IGameObserver* observer) {
    observers_.erase(std::remove(observers_.begin(), observers_.end(), observer), observers_.end());
}

void GameSession::notifyObservers(const GameEvent& event) {
    // Work on a snapshot so an observer may safely unsubscribe during callback.
    const auto observers = observers_;
    for (IGameObserver* observer : observers) {
        if (observer && std::find(observers_.begin(), observers_.end(), observer) != observers_.end())
            observer->onGameEvent(event);
    }
}

} // namespace war
