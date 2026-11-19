#ifndef PVZ_LOGIC_WORLD_WORLDCONTEXT_H
#define PVZ_LOGIC_WORLD_WORLDCONTEXT_H

namespace logic {

class Plant;
class Zombie;

// What entities may ask the world during their update. World implements it;
// the tests use a fake one. More functions follow (spawnProjectile, spawnSun, ...).
class WorldContext {
public:
    virtual ~WorldContext() = default;

    // The (living) plant this zombie touches right now, or nullptr.
    // Asked again every tick, so nobody has to store a Plant*.
    [[nodiscard]] virtual Plant* plantInFrontOf(const Zombie& zombie) = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_WORLD_WORLDCONTEXT_H
