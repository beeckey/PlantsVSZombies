#include "logic/model/plants/WallNut.h"

namespace logic {


WallNut::WallNut(Vec2 position, float width, float height, Cell cell, const PlantStats& stats)
    : Plant(PlantType::WallNut, position, width, height, cell, stats) {
}

void WallNut::update(WorldContext& context) {
    // walnut doesn't do anything really
}

} // namespace logic
