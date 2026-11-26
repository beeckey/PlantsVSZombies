#ifndef PVZ_LOGIC_FACTORY_MODELFACTORY_H
#define PVZ_LOGIC_FACTORY_MODELFACTORY_H

#include "logic/config/Stats.h"
#include "logic/core/Types.h"

#include <memory>

namespace logic {

class Plant;
class Zombie;
class Projectile;
class Sun;
class LawnMower;

// Makes the bare models (no views): the right subclass for a type, with its stats, size and start
// position. Both concrete factories (GUI and headless) use it, so this code is written only once;
// the GUI factory then attaches a view. The only place that turns a PlantType/ZombieType into a class.
class ModelFactory {
public:
    explicit ModelFactory(std::shared_ptr<const Stats> stats);

    [[nodiscard]] std::unique_ptr<Plant> makePlant(PlantType type, Cell cell) const;
    [[nodiscard]] std::unique_ptr<Zombie> makeZombie(ZombieType type, int lane) const;
    [[nodiscard]] std::unique_ptr<Projectile> makeProjectile(const Shot& shot) const;
    [[nodiscard]] std::unique_ptr<Sun> makeSun(int id, Vec2 position, float landingY) const;
    [[nodiscard]] std::unique_ptr<LawnMower> makeLawnMower(int lane) const;

private:
    std::shared_ptr<const Stats> stats;
};

} // namespace logic

#endif // PVZ_LOGIC_FACTORY_MODELFACTORY_H
