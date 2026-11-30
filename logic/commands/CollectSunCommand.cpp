#include "logic/commands/CollectSunCommand.h"
#include "logic/world/World.h"

namespace logic {

CollectSunCommand::CollectSunCommand(int id) : id{id}{
}

void CollectSunCommand::execute(World& world) const {
    world.collectSun(id);
}

} // namespace logic
