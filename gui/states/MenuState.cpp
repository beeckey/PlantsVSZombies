#include "gui/states/MenuState.h"
#include "gui/GameContext.h"
#include "gui/StateManager.h"
#include "gui/states/LevelState.h"
#include <SFML/Graphics/Text.hpp>
#include <string>
#include <vector>

namespace gui {

MenuState::MenuState(StateManager& manager, GameContext& context) : State(manager, context),
    playButton{sf::FloatRect{{300.0f, 450.0f}, {200.0f, 60.0f}}, "Play"} {
}

void MenuState::handleEvent(const sf::Event& event) {
    if (const auto* click = event.getIf<sf::Event::MouseButtonReleased>()) {
        const sf::Vector2f pixel {static_cast<float>(click -> position.x),
        static_cast<float>(click -> position.y)};
        if (click -> button  == sf::Mouse::Button::Left and playButton.contains(pixel)) {
            context.score = std::make_shared<logic::Score>(context.stats); //a new game
            manager.replace(std::make_unique<LevelState>(manager, context, 0)); //menu -> level 1
        }
    }

}

void MenuState::update(float dt) {
}

void MenuState::render() {
    sf::Text title{context.font, "Plants vs. Zombies", 48};
    title.setPosition({200.0f, 60.0f});
    context.window.draw(title);

    // the top 5 (visible at game launch)
    sf::Text header{context.font, "Highscores", 32};
    header.setPosition({300.0f, 180.0f});
    context.window.draw(header);

    const std::vector<int>& top = context.highscores.getTop();
    if (top.empty()) {
        sf::Text none{context.font, "No scores yet", 24};
        none.setPosition({300.0f, 230.0f});
        context.window.draw(none);
    }
    for (std::size_t i = 0; i < top.size(); ++i) {
        sf::Text line{context.font, std::to_string(i + 1) + ". " + std::to_string(top[i]), 24};
        line.setPosition({300.0f, 230.0f + 40.0f * static_cast<float>(i)});   // every line 40 px lower
        context.window.draw(line);
    }

    playButton.draw(context.window, context.font);
}

} // namespace gui
