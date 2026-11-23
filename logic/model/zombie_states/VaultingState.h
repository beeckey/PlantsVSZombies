#ifndef PVZ_LOGIC_MODEL_ZOMBIE_STATES_VAULTINGSTATE_H
#define PVZ_LOGIC_MODEL_ZOMBIE_STATES_VAULTINGSTATE_H

#include "logic/model/zombie_states/ZombieState.h"

namespace logic {

// The Pole Vaulter jumps over the plant in front of it. Always takes VAULT_TICKS ticks:
// a slow doesn't make the jump longer. Afterwards it switches back to WalkingState.
class VaultingState : public ZombieState {
public:
    static constexpr int VAULT_TICKS = 60;

    std::unique_ptr<ZombieState> update(Zombie& zombie, WorldContext& context) override;

    [[nodiscard]] std::string_view getName() const override;

private:
    int ticksInAir = 0;
    float distancePerTick = 0.0f;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_ZOMBIE_STATES_VAULTINGSTATE_H
