#ifndef PVZ_LOGIC_MODEL_ZOMBIE_STATES_ZOMBIESTATE_H
#define PVZ_LOGIC_MODEL_ZOMBIE_STATES_ZOMBIESTATE_H

#include <memory>
#include <string_view>

namespace logic {

class Zombie;
class WorldContext;

class ZombieState {
public:
    virtual ~ZombieState() = default;

    // Returns the next state, or nullptr to stay in this state.
    virtual std::unique_ptr<ZombieState> update(Zombie& zombie, WorldContext& context) = 0;

    [[nodiscard]] virtual std::string_view getName() const = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_ZOMBIE_STATES_ZOMBIESTATE_H
