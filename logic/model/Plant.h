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
    // The only place where a plant dies: eaten, exploded itself, or (later) shoveled. Sends Died, only once.
    void kill();
    [[nodiscard]] Cell getCell() const;
    [[nodiscard]] PlantType getType() const;

    // Called when a zombie touches this plant (PotatoMine explodes). Does nothing by default.
    virtual void onZombieContact(WorldContext& context);
    // Called when a pea passes through this plant (Torchwood lights it). Does nothing by default.
    virtual void onPeaPass(Projectile& projectile);

protected: // only subclasses make a Plant
    // type: which plant this is, given by the subclass itself (a Peashooter is always a Peashooter).
    Plant(PlantType type, Vec2 position, float width, float height, Cell cell, const PlantStats& stats);

    // EntityModel's event (type, x, y) + identifier (plantName(type)), lane (row) and column.
    [[nodiscard]] Event makeEvent(EventType eventType) const override;

    Cell cell;
    int health = 0;

private:
    PlantType type = PlantType::Sunflower;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_PLANT_H
