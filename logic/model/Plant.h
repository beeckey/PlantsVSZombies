#ifndef PVZ_LOGIC_MODEL_PLANT_H
#define PVZ_LOGIC_MODEL_PLANT_H

#include "logic/model/EntityModel.h"
#include "logic/config/Stats.h"

namespace logic {

class WorldContext;
class Projectile;


class Plant : public EntityModel {
public:
    void takeDamage(int damage);
    [[nodiscard]] Cell getCell() const;

    // Called when a zombie touches this plant (PotatoMine explodes). Does nothing by default.
    virtual void onZombieContact(WorldContext& context);
    // Called when a pea passes through this plant (Torchwood lights it). Does nothing by default.
    virtual void onPeaPass(Projectile& projectile);

protected: // only subclasses make a Plant
    Plant(Vec2 position, float width, float height, Cell cell, const PlantStats& stats);

    Cell cell;
    int health = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_PLANT_H
