#ifndef PVZ_GUI_STATES_LEVELCLEAREDSTATE_H
#define PVZ_GUI_STATES_LEVELCLEAREDSTATE_H

#include "gui/Button.h"
#include "gui/states/State.h"

#include <cstddef>

namespace gui {

// Pushed on top of the LevelState when a level (not the last one) is cleared: "Level cleared!", the score so
// far and a Next level button, which starts the next level with a new World (the Score carries over: it lives
// in the context). The cleared level stays drawn underneath.
class LevelClearedState final : public State {
public:
    // clearedLevel: the index of the level that was just cleared.
    LevelClearedState(StateManager& manager, GameContext& context, std::size_t clearedLevel);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void render() override;

private:
    std::size_t clearedLevel = 0;
    Button nextButton;
};

} // namespace gui

#endif // PVZ_GUI_STATES_LEVELCLEAREDSTATE_H
