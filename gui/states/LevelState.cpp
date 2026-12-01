#include "gui/states/LevelState.h"
#include "gui/GameContext.h"
#include "gui/StateManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include "logic/config/ConfigLoader.h"
#include "logic/errors/ConfigError.h"
#include <algorithm>

namespace gui {

LevelState::LevelState(StateManager& manager, GameContext& context, std::size_t levelIndex)
    : State(manager, context), levelIndex{levelIndex}, camera{sf::FloatRect{{40.0f, 80.0f}, {720.0f, 500.0f}}} {
    if (!background.loadFromFile("assets/pvz_sprite_pack/background_day.png")) {
        throw logic::ConfigError{"assets/pvz_sprite_pack/background_day.png", "", "cannot load the background"};
    }
    const logic::LevelConfig level = logic::ConfigLoader::loadLevel(context.levels.at(levelIndex));
    factory = std::make_shared<ConcreteFactory>(context.stats, context.atlas,
    [this](std::shared_ptr<EntityView> view) { views.push_back(std::move(view)); });
    world = std::make_unique<logic::World>(context.stats, level, factory);
    world->addObserverToAll(context.score);
}

void LevelState::handleEvent(const sf::Event& event) {
}

void LevelState::tick() {
    world -> update();
}

void LevelState::update(float dt) {
    for (const std::shared_ptr<EntityView>& view : views) { view -> animate(dt); }
    std::erase_if(views, [](const std::shared_ptr<EntityView>& view) { return view -> isFinished(); });
}

void LevelState::render() {
    sf::Sprite sprite{background};
    sprite.setPosition({-220.0f, 0.0f});      // the sprite pack: the visible part of the image is x 220-1020
    context.window.draw(sprite);

    std::stable_sort(views.begin(), views.end(),
    [](const std::shared_ptr<EntityView>& a, const std::shared_ptr<EntityView>& b) {
        return a->getDrawOrder() < b->getDrawOrder();
    });
    for (const std::shared_ptr<EntityView>& view : views) { view->draw(context.window, camera); }
}

} // namespace gui
