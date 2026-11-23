#ifndef PVZ_LOGIC_MODEL_PLANTS_WALLNUT_H
#define PVZ_LOGIC_MODEL_PLANTS_WALLNUT_H

#include "logic/model/Plant.h"

namespace logic {

// Does nothing but block zombies: it only has a lot of health (from the config).
class WallNut : public Plant {
public:
    WallNut(Vec2 position, float width, float height, Cell cell, const PlantStats& stats);

    void update(WorldContext& context) override;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_PLANTS_WALLNUT_H
