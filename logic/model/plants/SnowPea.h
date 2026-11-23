#ifndef PVZ_LOGIC_MODEL_PLANTS_SNOWPEA_H
#define PVZ_LOGIC_MODEL_PLANTS_SNOWPEA_H

#include "logic/model/plants/ShooterPlant.h"

namespace logic {

// Like the Peashooter, but its frozen pea also slows the zombie it hits
// (slowFactor for slowDuration ticks).
class SnowPea : public ShooterPlant {
public:
    SnowPea(Vec2 position, float width, float height, Cell cell, const PlantStats& stats);

protected:
    [[nodiscard]] Shot makeShot() const override;

private:
    float slowFactor = 1.0f;
    int slowDuration = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_PLANTS_SNOWPEA_H
