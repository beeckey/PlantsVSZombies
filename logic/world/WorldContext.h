#ifndef PVZ_LOGIC_WORLD_WORLDCONTEXT_H
#define PVZ_LOGIC_WORLD_WORLDCONTEXT_H

#include "logic/core/Types.h"

#include <vector>

namespace logic {

class Plant;
class Zombie;
class Projectile;
class LawnMower;

// What entities may ask the world during their update. World implements it;
// the tests use a fake one. More functions follow (spawnProjectile, spawnSun, ...).
class WorldContext {
public:
    virtual ~WorldContext() = default;

    // The (living) plant this zombie touches right now, or nullptr.
    // Asked again every tick, so nobody has to store a Plant*.
    [[nodiscard]] virtual Plant* plantInFrontOf(const Zombie& zombie) = 0;

    // Kills every zombie within radius cells of center (DeathCause::Explosion).
    // Radius 0 = only that cell (Potato Mine), radius 1 = the 3x3 around it (Cherry Bomb).
    virtual void explode(Cell center, int radius) = 0;

    // Makes a new sun at this position (a Sunflower producing). The World owns the Sun.
    virtual void spawnSun(Vec2 position) = 0;

    // True if a (living) zombie is in this lane, to the right of x (a shooter only fires then).
    [[nodiscard]] virtual bool hasZombieAhead(int lane, float x) = 0;

    // Makes a new projectile from this shot (a ShooterPlant firing). The World owns the Projectile.
    virtual void spawnProjectile(const Shot& shot) = 0;

    // The (living) zombie this projectile hits right now, or nullptr: a zombie in the same lane whose
    // hitbox overlaps the projectile. Several overlap -> the leftmost one; same x -> the one that
    // came on the lawn first (first in the World's list), so replays always give the same result.
    [[nodiscard]] virtual Zombie* zombieHitBy(const Projectile& projectile) = 0;

    // The (living) plant this projectile flies through right now, or nullptr:
    // a plant in the same lane whose hitbox overlaps the projectile.
    [[nodiscard]] virtual Plant* plantPassedBy(const Projectile& projectile) = 0;

    // Every (living) zombie this lawn mower touches right now: zombies in the same lane whose
    // hitbox overlaps the mower. A list, because a mower kills all of them, not just the first.
    [[nodiscard]] virtual std::vector<Zombie*> zombiesHitBy(const LawnMower& mower) = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_WORLD_WORLDCONTEXT_H
