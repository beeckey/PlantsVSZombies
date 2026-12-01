#ifndef PVZ_GUI_LEVELINPUT_H
#define PVZ_GUI_LEVELINPUT_H

#include "logic/commands/Command.h"
#include "logic/core/Types.h"

#include <memory>
#include <optional>

namespace logic {
class World;
} // namespace logic

namespace gui {

// What the player has in hand: a seed packet (a plant) or the shovel.
struct Tool {
    bool shovel = false;
    logic::PlantType plant = logic::PlantType::Sunflower;
};

// Turns clicks on the lawn into Commands. Which packet or tool is selected is state of the representation,
// not of the World (as the assignment says), so it lives here. The LevelState executes the Command, the same
// way the replay does.
class LevelInput {
public:
    // A click on a packet or the shovel: select it, or unselect it when it was already selected.
    void toggle(Tool tool);
    // Right click, or after a successful action: nothing in hand anymore.
    void clear();
    [[nodiscard]] const std::optional<Tool>& getSelected() const;

    // A click on the lawn, at this world position. A sun there is always collected (also with a packet in hand);
    // otherwise, in a cell of the lawn: plant the selected plant there, or shovel there. nullptr: nothing to do.
    [[nodiscard]] std::unique_ptr<logic::Command> onLawnClick(logic::Vec2 position, const logic::World& world) const;

private:
    std::optional<Tool> selected;
};

} // namespace gui

#endif // PVZ_GUI_LEVELINPUT_H
