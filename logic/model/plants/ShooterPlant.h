#ifndef PVZ_LOGIC_MODEL_PLANTS_SHOOTERPLANT_H
#define PVZ_LOGIC_MODEL_PLANTS_SHOOTERPLANT_H

#include "logic/model/Plant.h"

namespace logic {

// Everything Peashooter and SnowPea share (Template Method): update() does the timer and
// the shooting, the subclass only decides what the pea looks like (makeShot).
// The timer only counts while there is a zombie ahead in its lane.
class ShooterPlant : public Plant {
public:
    void update(WorldContext& context) override;

protected: // only subclasses make a ShooterPlant
    ShooterPlant(PlantType type, Vec2 position, float width, float height, Cell cell, const PlantStats& stats);

    // The pea this plant fires: a normal one (Peashooter) or a frozen one (SnowPea).
    [[nodiscard]] virtual Shot makeShot() const = 0;
    // A shot with what every shooter has in common: position, lane, damage. Type and slow keep their defaults.
    [[nodiscard]] Shot makeBasicShot() const;

    int damage = 0;

private:
    int ticksUntilShot = 0;
    int fireInterval = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_PLANTS_SHOOTERPLANT_H
