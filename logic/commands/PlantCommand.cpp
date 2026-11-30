#include "logic/commands/PlantCommand.h"
#include "logic/world/World.h"

namespace logic {

PlantCommand::PlantCommand(PlantType type, Cell cell) : cell{cell}, type{type}{
}

void PlantCommand::execute(World& world) const {
    world.plant(type, cell);
}

} // namespace logic
