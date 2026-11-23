#include "logic/model/zombie_states/VaultingState.h"
#include "logic/model/zombie_states/WalkingState.h"
#include "logic/model/Zombie.h"
#include "logic/model/Plant.h"
#include "logic/world/WorldContext.h"

namespace logic {

std::unique_ptr<ZombieState> VaultingState::update(Zombie& zombie, WorldContext& context) {
    if (ticksInAir == 0) {
        Plant* plant = context.plantInFrontOf(zombie);
        if (plant == nullptr) {
            return std::make_unique<WalkingState>();
        }
        float landingX = plant -> getHitbox().left() - zombie.getHitbox().width/2 - 0.0001f;
        float distance = zombie.getPosition().x - landingX;
        distancePerTick = distance / VAULT_TICKS;
    }
    zombie.move(distancePerTick);
    ticksInAir ++;
    if (ticksInAir == VAULT_TICKS) {
        return std::make_unique<WalkingState>();
    }
    return nullptr;
}

std::string_view VaultingState::getName() const {
    return "Vaulting";
}

} // namespace logic
