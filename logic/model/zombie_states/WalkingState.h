#ifndef PVZ_LOGIC_MODEL_ZOMBIE_STATES_WALKINGSTATE_H
#define PVZ_LOGIC_MODEL_ZOMBIE_STATES_WALKINGSTATE_H

#include "logic/model/zombie_states/ZombieState.h"

namespace logic {

class WalkingState : public ZombieState {
public:
    std::unique_ptr<ZombieState> update(Zombie& zombie, WorldContext& context) override;

    [[nodiscard]] std::string_view getName() const override;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_ZOMBIE_STATES_WALKINGSTATE_H
