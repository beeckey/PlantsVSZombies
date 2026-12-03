#ifndef PVZ_GUI_STATES_MENUSTATE_H
#define PVZ_GUI_STATES_MENUSTATE_H

#include "gui/Button.h"
#include "gui/states/State.h"
#include <SFML/Graphics/Texture.hpp>

namespace gui {

// The start screen: the title, the top 5 scores (visible at game launch, as the assignment asks) and the
// Play button, which starts a new game: a new Score and the first level.
class MenuState final : public State {
public:
    MenuState(StateManager& manager, GameContext& context);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void render() override;

private:
    Button playButton;
    sf::Texture background;
};

} // namespace gui

#endif // PVZ_GUI_STATES_MENUSTATE_H
