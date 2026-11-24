#ifndef PVZ_LOGIC_MODEL_PLANTS_TORCHWOOD_H
#define PVZ_LOGIC_MODEL_PLANTS_TORCHWOOD_H

#include "logic/model/Plant.h"

namespace logic {

// Changes the peas that fly through it: a frozen pea thaws into a normal pea,
// a normal pea becomes a fire pea (damage times damageMultiplier), a fire pea stays a fire pea.
// It doesn't shoot or do anything by itself.
class Torchwood : public Plant {
public:
    Torchwood(Vec2 position, float width, float height, Cell cell, const PlantStats& stats);

    void update(WorldContext& context) override;

    void onPeaPass(Projectile& projectile) override;

private:
    float damageMultiplier = 1.0f;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_PLANTS_TORCHWOOD_H
