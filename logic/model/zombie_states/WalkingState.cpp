#include "logic/model/zombie_states/WalkingState.h"
#include "logic/model/Zombie.h"

namespace logic {

std::unique_ptr<ZombieState> WalkingState::update(Zombie& zombie, WorldContext& context) {
    zombie.move();
    return nullptr;   // stay in WalkingState
}

std::string_view WalkingState::getName() const {
    return "Walking";
}


} // namespace logic
