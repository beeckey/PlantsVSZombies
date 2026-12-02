#ifndef PVZ_GUI_STATES_PAUSEDSTATE_H
#define PVZ_GUI_STATES_PAUSEDSTATE_H

#include "gui/Button.h"
#include "gui/states/State.h"

namespace gui {

// The pause menu, pushed on top of the LevelState with Esc. The level stays on the stack: it is still drawn
// (under a dark layer) but gets no ticks, so it stands still. Continue (or Esc again) pops this state and the
// level goes on where it was; Home goes back to the menu and the game is discarded (no highscore).
class PausedState final : public State {
public:
    PausedState(StateManager& manager, GameContext& context);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    // A half-transparent dark rectangle over the whole window, "Paused" and the two buttons.
    void render() override;

private:
    Button continueButton;
    Button homeButton;
};

} // namespace gui

#endif // PVZ_GUI_STATES_PAUSEDSTATE_H
