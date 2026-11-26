#ifndef PVZ_LOGIC_FACTORY_ABSTRACTFACTORY_H
#define PVZ_LOGIC_FACTORY_ABSTRACTFACTORY_H

#include "logic/core/Types.h"

#include <memory>

namespace logic {

class Plant;
class Zombie;
class Projectile;
class Sun;
class LawnMower;

// Abstract Factory: how the World asks for new entities, without knowing anything about views.
// The GUI implements it with a factory that attaches the right View to each model; the headless
// executable (and the tests) with one that attaches nothing. The World only knows this interface.
class AbstractFactory {
public:
    virtual ~AbstractFactory() = default;

    [[nodiscard]] virtual std::unique_ptr<Plant> createPlant(PlantType type, Cell cell) = 0;
    // A zombie in this lane, just right of the lawn (it walks in from there).
    [[nodiscard]] virtual std::unique_ptr<Zombie> createZombie(ZombieType type, int lane) = 0;
    [[nodiscard]] virtual std::unique_ptr<Projectile> createProjectile(const Shot& shot) = 0;
    // A sun with the id the World gave it, starting at position and landing on landingY.
    [[nodiscard]] virtual std::unique_ptr<Sun> createSun(int id, Vec2 position, float landingY) = 0;
    // The mower of this lane, waiting just left of the lawn.
    [[nodiscard]] virtual std::unique_ptr<LawnMower> createLawnMower(int lane) = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_FACTORY_ABSTRACTFACTORY_H
