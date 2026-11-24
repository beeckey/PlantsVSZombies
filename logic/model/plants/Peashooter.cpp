#include "logic/model/plants/Peashooter.h"

namespace logic {


Peashooter::Peashooter(Vec2 position, float width, float height, Cell cell, const PlantStats& stats)
    : ShooterPlant(PlantType::Peashooter, position, width, height, cell, stats) {
}

Shot Peashooter::makeShot() const {
    return makeBasicShot();
}

} // namespace logic
