#ifndef PVZ_LOGIC_MODEL_PLANTS_SUNFLOWER_H
#define PVZ_LOGIC_MODEL_PLANTS_SUNFLOWER_H

#include "logic/model/Plant.h"

namespace logic {

// Makes a sun (context.spawnSun) firstSun ticks after being planted,
// and after that every sunInterval ticks. The World makes and owns the Sun itself.
class Sunflower : public Plant {
public:
    Sunflower(Vec2 position, float width, float height, Cell cell, const PlantStats& stats);

    void update(WorldContext& context) override;

private:
    int ticksUntilSun = 0;
    int sunInterval = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_PLANTS_SUNFLOWER_H
