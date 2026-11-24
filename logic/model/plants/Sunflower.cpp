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
    if (ticksUntilSun <= 0){context.spawnSun(position); ticksUntilSun = sunInterval;}
}

} // namespace logic
