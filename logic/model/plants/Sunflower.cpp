#include "logic/model/plants/Sunflower.h"
#include "logic/world/WorldContext.h"

namespace logic {


Sunflower::Sunflower(Vec2 position, float width, float height, Cell cell, const PlantStats& stats)
    : Plant(PlantType::Sunflower, position, width, height, cell, stats), ticksUntilSun(stats.firstSun),
    sunInterval(stats.sunInterval){
}

void Sunflower::update(WorldContext& context) {
    if (isDead()){return;}
    ticksUntilSun --;
    if (ticksUntilSun <= 0) {
        // the sun appears on the Sunflower's face, a bit above the middle of its cell
        context.spawnSun(Vec2{position.x, position.y - CELL_HEIGHT * 0.2f});
        ticksUntilSun = sunInterval;
    }
}

} // namespace logic
