#ifndef PVZ_GUI_STATES_LEVELSTATE_H
#define PVZ_GUI_STATES_LEVELSTATE_H

#include "gui/Camera.h"
#include "gui/ConcreteFactory.h"
#include "gui/Hud.h"
#include "gui/LevelInput.h"
#include "gui/states/State.h"
#include "gui/views/EntityView.h"
#include "logic/world/World.h"

#include <SFML/Graphics/Texture.hpp>

#include <cstddef>
#include <memory>
#include <vector>

namespace gui {

// Playing one level: makes a new World for it (with a ConcreteFactory), runs its ticks and draws it with the
// views of its entities and the HUD. A click becomes a Command (LevelInput) that is executed on the World, the
// same actions as the replay; an action the game doesn't allow (InvalidActionError) simply does nothing.
class LevelState final : public State {
public:
    // levelIndex: which level of context.levels (0 = the first). Throws a ConfigError when its file is wrong.
    LevelState(StateManager& manager, GameContext& context, std::size_t levelIndex);

    // Left click: on a packet or the shovel -> select it; on the lawn -> the LevelInput's Command, executed.
    // Right click: put the tool away.
    void handleEvent(const sf::Event& event) override;
    // One logic step: world->update().
    void tick() override;
    // Every view animates; finished views are removed.
    void update(float dt) override;
    // The lawn (background_day.png), then every view in draw order (row by row, then by layer).
    void render() override;

private:
    std::size_t levelIndex = 0;
    Camera camera;
    sf::Texture background;
    std::shared_ptr<ConcreteFactory> factory;
    std::unique_ptr<logic::World> world;
    std::vector<std::shared_ptr<EntityView>> views;
    Hud hud;
    LevelInput input;
};

} // namespace gui

#endif // PVZ_GUI_STATES_LEVELSTATE_H
