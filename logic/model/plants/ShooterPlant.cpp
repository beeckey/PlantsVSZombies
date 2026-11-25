#include "logic/model/plants/ShooterPlant.h"
#include "logic/world/WorldContext.h"

namespace logic {

ShooterPlant::ShooterPlant(PlantType type, Vec2 position, float width, float height, Cell cell, const PlantStats& stats)
    : Plant(type, position, width, height, cell, stats), damage(stats.damage),
    ticksUntilShot(stats.fireInterval), fireInterval(stats.fireInterval){
}

void ShooterPlant::update(WorldContext& context) {
    if (isDead()) {return;}
    if (not context.hasZombieAhead(cell.row, position.x)) {return;}
    ticksUntilShot --;
    if (ticksUntilShot <= 0) {
        context.spawnProjectile(makeShot());
        notifyObservers(makeEvent(EventType::Shot));
        ticksUntilShot = fireInterval;
    }
}
Shot ShooterPlant::makeBasicShot() const {
    Shot shot;
    shot.position = position;
    shot.lane = cell.row;
    shot.damage = damage;
    return shot;
}

} // namespace logic
