#ifndef PVZ_LOGIC_MODEL_PLANTS_POTATOMINE_H
#define PVZ_LOGIC_MODEL_PLANTS_POTATOMINE_H

#include "logic/model/Plant.h"

namespace logic {

// Arms itself after armTime ticks. An armed mine explodes when a zombie touches it:
// every zombie in its own cell dies, and the mine is gone. Unarmed, it is just a weak plant.
class PotatoMine : public Plant {
public:
    PotatoMine(Vec2 position, float width, float height, Cell cell, const PlantStats& stats);

    void update(WorldContext& context) override;

    // Armed: explode (context.explode) and die. Not armed: nothing happens.
    void onZombieContact(WorldContext& context) override;

    [[nodiscard]] bool isArmed() const;

private:
    int ticksUntilArmed = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_PLANTS_POTATOMINE_H
