#ifndef PVZ_LOGIC_MODEL_ZOMBIES_NEWSPAPERZOMBIE_H
#define PVZ_LOGIC_MODEL_ZOMBIES_NEWSPAPERZOMBIE_H

#include "logic/model/Zombie.h"

namespace logic {

// Holds a newspaper (its armour). When the newspaper is destroyed, it becomes angry:
// it walks at angrySpeed and bites every angryBiteInterval ticks.
class NewspaperZombie : public Zombie {
public:
    NewspaperZombie(Vec2 position, float width, float height, int lane, const ZombieStats& stats);

    [[nodiscard]] bool isAngry() const;

protected:
    void onArmourLost() override;

private:
    float angrySpeed = 0.0f;
    int angryBiteInterval = 0;
    bool angry = false;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_ZOMBIES_NEWSPAPERZOMBIE_H
