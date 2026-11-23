#ifndef PVZ_LOGIC_MODEL_PLANTS_PEASHOOTER_H
#define PVZ_LOGIC_MODEL_PLANTS_PEASHOOTER_H

#include "logic/model/plants/ShooterPlant.h"

namespace logic {

// Fires a normal pea every fireInterval ticks while a zombie is ahead in its lane.
class Peashooter : public ShooterPlant {
public:
    Peashooter(Vec2 position, float width, float height, Cell cell, const PlantStats& stats);

protected:
    [[nodiscard]] Shot makeShot() const override;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_PLANTS_PEASHOOTER_H
