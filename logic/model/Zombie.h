#ifndef PVZ_LOGIC_MODEL_ZOMBIE_H
#define PVZ_LOGIC_MODEL_ZOMBIE_H

#include "logic/model/EntityModel.h"

namespace logic {

class WorldContext;
enum class DeathCause;

/// Zie class diagram 1.
class Zombie : public EntityModel {
public:
    Zombie(Vec2 position, float width, float height);

    void update(WorldContext& context) override;

    void takeDamage(int damage);
    void kill(DeathCause cause);
    void applySlow(float factor, int ticks);
    void onReachPlant();
    [[nodiscard]] int getBiteDamage() const;

protected:
    virtual void onArmourLost();
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_ZOMBIE_H
