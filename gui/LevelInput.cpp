#include "gui/LevelInput.h"
#include "logic/commands/CollectSunCommand.h"
#include "logic/commands/PlantCommand.h"
#include "logic/commands/ShovelCommand.h"
#include "logic/world/Lawn.h"
#include "logic/world/World.h"

namespace gui {

void LevelInput::toggle(Tool tool) {
    const bool same = selected.has_value() and selected->shovel == tool.shovel
                  and (tool.shovel or selected -> plant == tool.plant);
    if (same) { clear(); } else { selected = tool; }
}

void LevelInput::clear() {
    selected.reset();
}

const std::optional<Tool>& LevelInput::getSelected() const {
    return selected;
}

std::unique_ptr<logic::Command> LevelInput::onLawnClick(logic::Vec2 position, const logic::World& world) const {
    //1. sun on this spot? Take it, no matter Tool
    if (const std::optional<int> sun = world.sunAt(position)) {
        return std::make_unique<logic::CollectSunCommand>(*sun);
    }

    //2. Which cell of Lawn? (click out of bounds doesn't have cell)
    const std::optional<logic::Cell> cell = logic::Lawn::worldToCell(position);

    //3. Nothing in hand or no cell?
    if (!selected or !cell) { return nullptr; }

    //4. Shovel?
    if (selected -> shovel) { return std::make_unique<logic::ShovelCommand>(*cell); }

    //5. else: plant in hand, plant in cell
    return std::make_unique<logic::PlantCommand>(selected -> plant, *cell);
}

} // namespace gui
