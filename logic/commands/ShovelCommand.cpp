#include "logic/commands/ShovelCommand.h"
#include "logic/world/World.h"

namespace logic {
    ShovelCommand::ShovelCommand(Cell cell) : cell{cell}{
}

void ShovelCommand::execute(World& world) const {
    world.shovel(cell);
}

} // namespace logic
