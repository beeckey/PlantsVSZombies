#include "logic/model/plants/CherryBomb.h"
#include "logic/world/WorldContext.h"

namespace logic {


CherryBomb::CherryBomb(Vec2 position, float width, float height, Cell cell, const PlantStats& stats)
    : Plant(PlantType::CherryBomb, position, width, height, cell, stats), ticksUntilExplosion(stats.fuseTime){
}

void CherryBomb::update(WorldContext& context) {
    if (isDead()) {return;}
    ticksUntilExplosion --;
    if (ticksUntilExplosion <= 0) {
        context.explode(cell, 1);
        notifyObservers(makeEvent(EventType::Exploded));
        kill();
    }
}

} // namespace logic
