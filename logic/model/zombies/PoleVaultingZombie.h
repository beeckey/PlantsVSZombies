#ifndef PVZ_LOGIC_MODEL_ZOMBIES_POLEVAULTINGZOMBIE_H
#define PVZ_LOGIC_MODEL_ZOMBIES_POLEVAULTINGZOMBIE_H

#include "logic/model/Zombie.h"

namespace logic {

// Runs with a pole (speed). The first plant it reaches, it jumps over (VaultingState)
// and loses its pole: from then on it walks at walkSpeed and eats like a normal zombie.
class PoleVaultingZombie : public Zombie {
public:
    PoleVaultingZombie(Vec2 position, float width, float height, int lane, const ZombieStats& stats);

    // With pole: vault. Without pole: eat (Zombie::onReachPlant).
    std::unique_ptr<ZombieState> onReachPlant() override;

    [[nodiscard]] bool hasPole() const;

private:
    bool pole = true;
    float walkSpeed = 0.0f;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_ZOMBIES_POLEVAULTINGZOMBIE_H
