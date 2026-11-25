#include "logic/model/zombies/PoleVaultingZombie.h"
#include "logic/model/zombie_states/ZombieState.h"
#include "logic/model/zombie_states/VaultingState.h"

namespace logic {


PoleVaultingZombie::PoleVaultingZombie(Vec2 position, float width, float height, int lane, const ZombieStats& stats)
    : Zombie(ZombieType::PoleVaulting, position, width, height, lane, stats), walkSpeed(stats.walkSpeed) {
}

std::unique_ptr<ZombieState> PoleVaultingZombie::onReachPlant() {
    if (pole) {
        pole = false;
        speed = walkSpeed;
        return std::make_unique<VaultingState>();
    }
    return Zombie::onReachPlant();
}

bool PoleVaultingZombie::hasPole() const {
    return pole;
}

} // namespace logic
