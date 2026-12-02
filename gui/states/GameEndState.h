#ifndef PVZ_GUI_STATES_GAMEENDSTATE_H
#define PVZ_GUI_STATES_GAMEENDSTATE_H

#include "gui/states/State.h"

namespace gui {

// The end of a game: won (the last level is cleared) or lost (a zombie entered the house). Pushed on top of
// the LevelState. When it is made, the final score goes into the highscores and they are saved (a game quit
// through the pause menu never gets here, so it is discarded). Enter goes back to the menu.
class GameEndState final : public State {
public:
    GameEndState(StateManager& manager, GameContext& context, bool won);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    // "You won!" or "Game over", the final score, "New highscore!" when it entered the table, "Press Enter".
    void render() override;

private:
    // TODO: members: won (bool) and whether the score entered the highscores (bool newHighscore)
    bool won = false;
    bool newHighscore = false;
};

} // namespace gui

#endif // PVZ_GUI_STATES_GAMEENDSTATE_H
