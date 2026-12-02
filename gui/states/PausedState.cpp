#include "gui/states/PausedState.h"
#include "gui/GameContext.h"
#include "gui/StateManager.h"
#include "gui/states/MenuState.h"
#include "SFML/Graphics/RectangleShape.hpp"
#include "SFML/Graphics/Text.hpp"

namespace gui {

    PausedState::PausedState(StateManager& manager, GameContext& context) : State(manager, context),
      continueButton{sf::FloatRect{{300.0f, 250.0f}, {200.0f, 60.0f}}, "Continue"},
      homeButton{sf::FloatRect{{300.0f, 340.0f}, {200.0f, 60.0f}}, "Home"} {
        }

void PausedState::handleEvent(const sf::Event& event) {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            if (key -> code == sf::Keyboard::Key::Escape) { manager.pop(); }       // Esc again: continue
            return;
        }
        if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
            const sf::Vector2f pixel{static_cast<float>(click->position.x), static_cast<float>(click->position.y)};
            if (continueButton.contains(pixel)) { manager.pop(); }
            else if (homeButton.contains(pixel)) { manager.reset(std::make_unique<MenuState>(manager, context)); }
        }
    }

void PausedState::update(float dt) {
}

void PausedState::render() {
        sf::RectangleShape shade{sf::Vector2f{context.window.getSize()}};      // as big as the window
        shade.setFillColor(sf::Color{0, 0, 0, 150});                           // black, 150/255 opaque
        context.window.draw(shade);

        sf::Text title{context.font, "Paused", 48};
        title.setPosition({320.0f, 150.0f});
        context.window.draw(title);

        continueButton.draw(context.window, context.font);
        homeButton.draw(context.window, context.font);
}

} // namespace gui
