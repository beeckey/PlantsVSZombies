#ifndef PVZ_GUI_STATES_LEVELSTATE_H
#define PVZ_GUI_STATES_LEVELSTATE_H

#include "gui/Camera.h"
#include "gui/ConcreteFactory.h"
#include "gui/states/State.h"
#include "logic/world/World.h"

#include <SFML/Graphics/Texture.hpp>

#include <cstddef>
#include <memory>

namespace gui {

// Playing one level: makes a new World for it (with a ConcreteFactory), runs its ticks and draws it.
// The input (seed packets, clicks) and the views of the entities follow in the next steps.
class LevelState final : public State {
public:
    // levelIndex: which level of context.levels (0 = the first). Throws a ConfigError when its file is wrong.
    LevelState(StateManager& manager, GameContext& context, std::size_t levelIndex);

    void handleEvent(const sf::Event& event) override;
    // One logic step: world->update().
    void tick() override;
    void update(float dt) override;
    // The lawn (background_day.png); the entities follow.
    void render() override;

private:
    std::size_t levelIndex = 0;
    Camera camera;
    sf::Texture background;
    std::shared_ptr<ConcreteFactory> factory;
    std::unique_ptr<logic::World> world;
};

} // namespace gui

#endif // PVZ_GUI_STATES_LEVELSTATE_H
