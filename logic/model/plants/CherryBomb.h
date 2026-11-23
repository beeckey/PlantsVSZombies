#ifndef PVZ_LOGIC_MODEL_PLANTS_CHERRYBOMB_H
#define PVZ_LOGIC_MODEL_PLANTS_CHERRYBOMB_H

#include "logic/model/Plant.h"

namespace logic {

// Explodes by itself fuseTime ticks after being planted: every zombie in the 3x3 cells
// around it dies, and the Cherry Bomb is gone. Zombies touching it change nothing.
class CherryBomb : public Plant {
public:
    CherryBomb(Vec2 position, float width, float height, Cell cell, const PlantStats& stats);

    void update(WorldContext& context) override;

private:
    int ticksUntilExplosion = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_PLANTS_CHERRYBOMB_H
