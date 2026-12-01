#include "gui/states/MenuState.h"
#include "gui/GameContext.h"
#include "gui/StateManager.h"
#include <SFML/Graphics/Text.hpp>

namespace gui {

MenuState::MenuState(StateManager& manager, GameContext& context) : State(manager, context) {
}

// TODO: nothing yet (the Play button comes with the LevelState)
void MenuState::handleEvent(const sf::Event& event) {
}

// TODO: nothing to animate
void MenuState::update(float dt) {
}

void MenuState::render() {
    sf::Text title{context.font, "Plants vs. Zombies", 48};
    title.setPosition({200.0f, 60.0f});
    context.window.draw(title);
}

} // namespace gui
