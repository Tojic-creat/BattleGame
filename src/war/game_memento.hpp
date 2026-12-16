#pragma once
#include "common.hpp"

namespace war {

// Memento: an opaque snapshot of the complete game state.
class GameMemento {
public:
    explicit GameMemento(std::string state) : state_(std::move(state)) {}
    const std::string& state() const { return state_; }

private:
    std::string state_;
};

// Caretaker: stores snapshots and controls the undo/redo history.
class GameHistory {
public:
    void remember(const std::string& state) {
        undo_.emplace_back(state);
        redo_.clear();
    }

    std::optional<std::string> undo(const std::string& currentState) {
        if (undo_.empty()) return std::nullopt;
        redo_.emplace_back(currentState);
        std::string previous = undo_.back().state();
        undo_.pop_back();
        return previous;
    }

    std::optional<std::string> redo(const std::string& currentState) {
        if (redo_.empty()) return std::nullopt;
        undo_.emplace_back(currentState);
        std::string next = redo_.back().state();
        redo_.pop_back();
        return next;
    }

private:
    std::vector<GameMemento> undo_;
    std::vector<GameMemento> redo_;
};

} // namespace war
