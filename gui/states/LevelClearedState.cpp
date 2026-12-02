#include "gui/states/LevelClearedState.h"
#include "gui/GameContext.h"
#include "gui/StateManager.h"
#include "gui/states/LevelState.h"
#include "SFML/Graphics/RectangleShape.hpp"
#include "SFML/Graphics/Text.hpp"

namespace gui {

LevelClearedState::LevelClearedState(StateManager& manager, GameContext& context, std::size_t clearedLevel)
    : State(manager, context), clearedLevel{clearedLevel}, nextButton{sf::FloatRect{
        {300.0f,340.0}, {200.0f, 60.0f}}, "Next level"}{
}

void LevelClearedState::handleEvent(const sf::Event& event) {
    // Enter: the next level
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key -> code == sf::Keyboard::Key::Enter) {
            manager.reset(std::make_unique<LevelState>(manager, context, clearedLevel + 1));
        }
        return;
    }
    // a click on the "Next level" button: the next level
    if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>()) {
        const sf::Vector2f pixel{static_cast<float>(click->position.x), static_cast<float>(click->position.y)};
        if (nextButton.contains(pixel)) {
            manager.reset(std::make_unique<LevelState>(manager, context, clearedLevel + 1));
        }
    }
}

void LevelClearedState::update(float dt) {
}

void LevelClearedState::render() {
    sf::RectangleShape shade{sf::Vector2f{context.window.getSize()}};
    shade.setFillColor(sf::Color{0, 0, 0, 150});
    context.window.draw(shade);

    sf::Text title{context.font, "Level cleared!", 56};
    title.setPosition({220.0f, 150.0f});
    context.window.draw(title);

    sf::Text score{context.font, "Score: " + std::to_string(context.score->getScore()), 32};
    score.setPosition({310.0f, 240.0f});
    context.window.draw(score);

    nextButton.draw(context.window, context.font);
}

} // namespace gui
