#include "logic/model/zombie_states/DyingState.h"
#include "logic/model/Zombie.h"

namespace logic {

    std::unique_ptr<ZombieState> DyingState::update(Zombie& zombie, WorldContext& context) {
        return nullptr;
    }

    std::string_view DyingState::getName() const {
        return "Dying";
    }

} // namespace logic
