#include "logic/model/plants/SnowPea.h"

namespace logic {


SnowPea::SnowPea(Vec2 position, float width, float height, Cell cell, const PlantStats& stats)
    : ShooterPlant(PlantType::SnowPea, position, width, height, cell, stats), slowFactor(stats.slowFactor),
    slowDuration(stats.slowDuration) {
}

Shot SnowPea::makeShot() const {
    Shot shot = makeBasicShot();
    shot.type = ProjectileType::Frozen;
    shot.slowFactor = slowFactor;
    shot.slowDuration = slowDuration;
    return shot;
}

} // namespace logic
