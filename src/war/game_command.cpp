#include "game_command.hpp"
#include "game_session.hpp"

namespace war {

bool NextRoundCommand::execute(GameSession& session) {
    if (session.gameOver()) return false;
    session.step();
    return true;
}

bool UndoGameCommand::execute(GameSession& session) { return session.undo(); }
bool RedoGameCommand::execute(GameSession& session) { return session.redo(); }

ChangeFormationCommand::ChangeFormationCommand(FormationType formation)
    : formation_(formation) {}

bool ChangeFormationCommand::execute(GameSession& session) {
    if (session.formation == formation_) return false;
    session.setFormation(formation_);
    return true;
}

bool GameCommandInvoker::execute(GameSession& session,
                                 std::unique_ptr<IGameCommand> command) const {
    if (!command) return false;
    return command->execute(session);
}

} // namespace war
