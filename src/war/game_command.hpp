#pragma once

#include "formation.hpp"

namespace war {

class GameSession;

// Command: wraps a user action so the UI does not call game logic directly.
class IGameCommand {
public:
    virtual ~IGameCommand() = default;
    virtual bool execute(GameSession& session) = 0;
};

class NextRoundCommand final : public IGameCommand {
public:
    bool execute(GameSession& session) override;
};

class UndoGameCommand final : public IGameCommand {
public:
    bool execute(GameSession& session) override;
};

class RedoGameCommand final : public IGameCommand {
public:
    bool execute(GameSession& session) override;
};

class ChangeFormationCommand final : public IGameCommand {
public:
    explicit ChangeFormationCommand(FormationType formation);
    bool execute(GameSession& session) override;
private:
    FormationType formation_;
};

class GameCommandInvoker {
public:
    bool execute(GameSession& session, std::unique_ptr<IGameCommand> command) const;
};

} // namespace war
