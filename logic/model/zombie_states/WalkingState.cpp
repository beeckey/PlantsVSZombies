#include "logic/model/zombie_states/WalkingState.h"
#include "logic/model/Zombie.h"
#include "logic/world/WorldContext.h"

namespace logic {

std::unique_ptr<ZombieState> WalkingState::update(Zombie& zombie, WorldContext& context) {
    if (context.plantInFrontOf(zombie) == nullptr) {
        zombie.move();
        return nullptr;
    }
    return zombie.onReachPlant();
}

std::string_view WalkingState::getName() const {
    return "Walking";
}


} // namespace logic
