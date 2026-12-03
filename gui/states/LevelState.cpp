#include "gui/states/LevelState.h"
#include "gui/GameContext.h"
#include "gui/StateManager.h"
#include "gui/states/GameEndState.h"
#include "gui/states/LevelClearedState.h"
#include "gui/states/PausedState.h"
#include <SFML/Graphics/Sprite.hpp>
#include "logic/config/ConfigLoader.h"
#include "logic/errors/ConfigError.h"
#include <algorithm>
#include "logic/errors/InvalidActionError.h"

namespace gui {

LevelState::LevelState(StateManager& manager, GameContext& context, std::size_t levelIndex)
    : State(manager, context), levelIndex{levelIndex}, camera{sf::FloatRect{{40.0f, 80.0f}, {720.0f, 500.0f}}},
    hud{context.atlas, context.font}{
    if (!background.loadFromFile("assets/pvz_sprite_pack/background_day.png")) {
        throw logic::ConfigError{"assets/pvz_sprite_pack/background_day.png", "", "cannot load the background"};
    }
    const logic::LevelConfig level = logic::ConfigLoader::loadLevel(context.levels.at(levelIndex));
    factory = std::make_shared<ConcreteFactory>(context.stats, context.atlas,
    [this](std::shared_ptr<EntityView> view) { views.push_back(std::move(view)); });
    world = std::make_unique<logic::World>(context.stats, level, factory);
    world -> addObserverToAll(context.score);
}

void LevelState::handleEvent(const sf::Event& event) {
    //0. pause game
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Escape) {
            manager.push(std::make_unique<PausedState>(manager, context));
        }
        return;
    }

    //1. Is it release click? If not, don't do anything
    const auto* click = event.getIf<sf::Event::MouseButtonPressed>();
    if (click == nullptr) { return; }
    const sf::Vector2f pixel{static_cast<float>(click->position.x), static_cast<float>(click->position.y)};

    //2. Right click? Explain what's in your hand
    if (click->button == sf::Mouse::Button::Right) { input.clear(); return; }

    //3. Click on packet? take or put back
    if (const std::optional<logic::PlantType> plant = hud.packetAt(pixel, *world)) {
        input.toggle(Tool{false, *plant});
        return;
    }

    //4. click on shovel? take or put back
    if (hud.isOnShovel(pixel)) {
        input.toggle(Tool{true, logic::PlantType::Sunflower});  // the plant doesn't matter for the shovel
        return;
    }

    //5. else: click on lawn, what does that mean? (-> onLawnClick)
    const logic::Vec2 position = camera.toWorld(pixel);
    const bool clickedSun = world->sunAt(position).has_value();          // was it a sun? (remember it now)
    const std::unique_ptr<logic::Command> command = input.onLawnClick(camera.toWorld(pixel), *world);

    //6. Is there something to do? do
    if (command) {
        try {
            command->execute(*world);
            if (!clickedSun) { input.clear(); }      // planted or shoveled: hand empty. A sun: keep the tool
        } catch (const logic::InvalidActionError&) {
            // not allowed: nothing happens
        }
    }
}

void LevelState::tick() {
    world -> update();
}

void LevelState::update(float dt) {
    for (const std::shared_ptr<EntityView>& view : views) { view -> animate(dt); }
    std::erase_if(views, [](const std::shared_ptr<EntityView>& view) { return view -> isFinished(); });

    if (world -> isLost()) {
        manager.push(std::make_unique<GameEndState>(manager, context, false));
    } else if (world -> isCleared()) {
        if (levelIndex + 1 == context.levels.size()) {
            manager.push(std::make_unique<GameEndState>(manager, context, true));          // the last level: won the game
        } else {
            manager.push(std::make_unique<LevelClearedState>(manager, context, levelIndex));
        }
    }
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

    hud.draw(context.window, *world, input, context.score -> getScore());
}

} // namespace gui
