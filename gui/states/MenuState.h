#ifndef PVZ_GUI_STATES_MENUSTATE_H
#define PVZ_GUI_STATES_MENUSTATE_H

#include "gui/states/State.h"

namespace gui {

// The start screen: the title and the top 5 scores (visible at game launch, as the assignment asks).
// The Play button comes with the LevelState.
class MenuState final : public State {
public:
    MenuState(StateManager& manager, GameContext& context);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void render() override;
};

} // namespace gui

#endif // PVZ_GUI_STATES_MENUSTATE_H
