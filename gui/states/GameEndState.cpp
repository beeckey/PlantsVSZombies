#include "gui/states/GameEndState.h"
#include "gui/GameContext.h"
#include "gui/StateManager.h"
#include "gui/states/MenuState.h"
#include "SFML/Graphics/RectangleShape.hpp"
#include "SFML/Graphics/Text.hpp"

namespace gui {

GameEndState::GameEndState(StateManager& manager, GameContext& context, bool won)
    : State(manager, context), won{won} {
    newHighscore = context.highscores.submit(context.score -> getScore());
    context.highscores.save();
}

void GameEndState::handleEvent(const sf::Event& event) {
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key -> code == sf::Keyboard::Key::Enter) {
            manager.reset(std::make_unique<MenuState>(manager, context));
        }
    }
}

void GameEndState::update(float dt) {
}

void GameEndState::render() {
    // a dark layer over the (frozen) level
    sf::RectangleShape shade{sf::Vector2f{context.window.getSize()}};
    shade.setFillColor(sf::Color{0, 0, 0, 150});
    context.window.draw(shade);

    // "You won!" or "Game over"
    sf::Text title{context.font, won ? "You won!" : "Game over", 56};
    title.setPosition({260.0f, 150.0f});
    context.window.draw(title);

    // the final score
    sf::Text score{context.font, "Score: " + std::to_string(context.score->getScore()), 32};
    score.setPosition({310.0f, 240.0f});
    context.window.draw(score);

    // only when the score entered the top 5
    if (newHighscore) {
        sf::Text highscore{context.font, "New highscore!", 28};
        highscore.setFillColor(sf::Color::Yellow);
        highscore.setPosition({300.0f, 290.0f});
        context.window.draw(highscore);
    }

    sf::Text hint{context.font, "Press Enter", 24};
    hint.setPosition({330.0f, 400.0f});
    context.window.draw(hint);
}
} // namespace gui
