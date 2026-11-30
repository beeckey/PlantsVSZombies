#ifndef PVZ_TESTS_SPYFACTORY_H
#define PVZ_TESTS_SPYFACTORY_H

#include "headless/HeadlessFactory.h"
#include "logic/config/ConfigLoader.h"
#include "logic/model/LawnMower.h"
#include "logic/model/Plant.h"
#include "logic/model/Projectile.h"
#include "logic/model/Sun.h"
#include "logic/model/Zombie.h"

#include <memory>
#include <vector>

namespace tests {

// A factory for the tests: makes the same models as the HeadlessFactory, but remembers what it made,
// so a test can reach entities the World owns (the World doesn't hand them out).
class SpyFactory final : public logic::AbstractFactory {
public:
    explicit SpyFactory(std::shared_ptr<const logic::Stats> stats) : real{std::move(stats)} {}

    std::unique_ptr<logic::Plant> createPlant(logic::PlantType type, logic::Cell cell) override {
        std::unique_ptr<logic::Plant> plant = real.createPlant(type, cell);
        plants.push_back(plant.get());
        return plant;
    }
    std::unique_ptr<logic::Zombie> createZombie(logic::ZombieType type, int lane) override {
        std::unique_ptr<logic::Zombie> zombie = real.createZombie(type, lane);
        zombies.push_back(zombie.get());
        return zombie;
    }
    std::unique_ptr<logic::Projectile> createProjectile(const logic::Shot& shot) override {
        std::unique_ptr<logic::Projectile> projectile = real.createProjectile(shot);
        projectiles.push_back(projectile.get());
        return projectile;
    }
    std::unique_ptr<logic::Sun> createSun(int id, logic::Vec2 position, float landingY) override {
        std::unique_ptr<logic::Sun> sun = real.createSun(id, position, landingY);
        suns.push_back(sun.get());
        return sun;
    }
    std::unique_ptr<logic::LawnMower> createLawnMower(int lane) override {
        std::unique_ptr<logic::LawnMower> mower = real.createLawnMower(lane);
        mowers.push_back(mower.get()); // not the owner: the World is
        return mower;
    }

    std::vector<logic::Plant*> plants; // careful: dangling once the plant is removed
    std::vector<logic::LawnMower*> mowers;
    std::vector<logic::Zombie*> zombies; // careful: a pointer is dangling once the World removed that zombie
    std::vector<logic::Projectile*> projectiles;
    std::vector<logic::Sun*> suns;

private:
    headless::HeadlessFactory real;
};

struct Setup {
    std::shared_ptr<const logic::Stats> stats;
    std::shared_ptr<SpyFactory> factory;
};

// The real stats (ctest runs from the project root) and a SpyFactory.
inline Setup makeSetup() {
    Setup setup;
    setup.stats = std::make_shared<const logic::Stats>(logic::ConfigLoader::loadStats("config/stats.json"));
    setup.factory = std::make_shared<SpyFactory>(setup.stats);
    return setup;
}

} // namespace tests

#endif // PVZ_TESTS_SPYFACTORY_H
