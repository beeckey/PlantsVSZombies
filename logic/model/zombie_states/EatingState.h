#ifndef PVZ_LOGIC_MODEL_ZOMBIE_STATES_EATINGSTATE_H
#define PVZ_LOGIC_MODEL_ZOMBIE_STATES_EATINGSTATE_H

#include "logic/model/zombie_states/ZombieState.h"

namespace logic {

class EatingState : public ZombieState {
public:
    std::unique_ptr<ZombieState> update(Zombie& zombie, WorldContext& context) override;

    [[nodiscard]] std::string_view getName() const override;

private:
    int ticksSinceLastBite = 0;
    bool touchedPlant = false;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_ZOMBIE_STATES_EATINGSTATE_H
