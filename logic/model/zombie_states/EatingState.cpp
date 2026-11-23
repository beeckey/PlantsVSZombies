#include "logic/model/zombie_states/EatingState.h"
#include "logic/model/zombie_states/WalkingState.h"
#include "logic/model/Zombie.h"
#include "logic/model/Plant.h"
#include "logic/world/WorldContext.h"

namespace logic {

std::unique_ptr<ZombieState> EatingState::update(Zombie& zombie, WorldContext& context) {
    Plant* plant = context.plantInFrontOf(zombie);
    if (plant == nullptr or plant->isDead()) {
        return std::make_unique<WalkingState>();
    }

    if (not touchedPlant) {
        plant -> onZombieContact(context);
        touchedPlant = true;
        if (plant -> isDead()) {
            return std::make_unique<WalkingState>();
        }
    }

    ticksSinceLastBite += 1;
    if (ticksSinceLastBite >= zombie.getBiteInterval()) {
        plant -> takeDamage(zombie.getBiteDamage());
        ticksSinceLastBite = 0;
    }
    return nullptr;
}

std::string_view EatingState::getName() const {
    return "Eating";
}

} // namespace logic
