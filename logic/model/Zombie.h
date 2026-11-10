#ifndef PVZ_LOGIC_MODEL_ZOMBIE_H
#define PVZ_LOGIC_MODEL_ZOMBIE_H

#include "logic/model/EntityModel.h"
#include "logic/config/Stats.h"

namespace logic {

class WorldContext;


class Zombie : public EntityModel {
public:
    Zombie(Vec2 position, float width, float height, int lane, const ZombieStats& stats);

    void update(WorldContext& context) override;

    void takeDamage(int damage);
    void kill(DeathCause cause);
    void applySlow(float factor, int ticks);
    void onReachPlant();
    [[nodiscard]] int getBiteDamage() const;
    [[nodiscard]] int getLane() const;

protected:
    virtual void onArmourLost();
    float speed = 0.0f;
    int health = 0;
    int armour = 0;
    int biteDamage = 0;
    int slowTicksLeft = 0;
    float slowFactor = 1.0f;
    int lane = 0;
    int biteInterval = 0; //amount of ticks between 2 bites
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_ZOMBIE_H
