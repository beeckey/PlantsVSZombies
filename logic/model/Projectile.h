#ifndef PVZ_LOGIC_MODEL_PROJECTILE_H
#define PVZ_LOGIC_MODEL_PROJECTILE_H

#include "logic/model/EntityModel.h"
#include "logic/config/Stats.h"

namespace logic {

// A pea: made by the World (through the factory) from a Shot. It flies to the right in its lane
// and hits the first zombie it meets: damage, plus a slow if it is a frozen pea. Then it is gone.
// It is also gone when it leaves the lawn on the right.
class Projectile : public EntityModel {
public:
    Projectile(Vec2 position, float width, float height, const Shot& shot, const ProjectileStats& stats);

    void update(WorldContext& context) override;

    [[nodiscard]] int getLane() const;
    [[nodiscard]] int getDamage() const;
    [[nodiscard]] ProjectileType getType() const;

    // Used by the Torchwood (it decides when; these only change the pea).
    // Becomes a normal pea: no slow any more.
    void thaw();
    // Becomes a fire pea: damage times multiplier.
    void ignite(float multiplier);

protected:
    // EntityModel's event (type, x, y) + identifier (projectileName(type)) and lane.
    [[nodiscard]] Event makeEvent(EventType eventType) const override;

private:
    // The only place where a pea disappears: it hit a zombie or left the lawn. Sends Died, only once.
    void kill();

    int damage = 0;
    int lane = 0;
    ProjectileType type = ProjectileType::Normal;
    float slowFactor = 1.0f;
    int slowDuration = 0;
    float speed = 0.0f;
    //entitymodel already has position
    int lastPassedColumn = -1; //prevents multiple ignites with one torchwood (multiple ticks)
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_PROJECTILE_H
