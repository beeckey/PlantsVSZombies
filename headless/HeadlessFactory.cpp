#include "headless/HeadlessFactory.h"
#include "logic/model/LawnMower.h"
#include "logic/model/Plant.h"
#include "logic/model/Projectile.h"
#include "logic/model/Sun.h"
#include "logic/model/Zombie.h"

namespace headless {

HeadlessFactory::HeadlessFactory(std::shared_ptr<const logic::Stats> stats) : models{std::move(stats)} {
}

std::unique_ptr<logic::Plant> HeadlessFactory::createPlant(logic::PlantType type, logic::Cell cell) {
    return models.makePlant(type, cell);
}

std::unique_ptr<logic::Zombie> HeadlessFactory::createZombie(logic::ZombieType type, int lane) {
    return models.makeZombie(type, lane);
}

std::unique_ptr<logic::Projectile> HeadlessFactory::createProjectile(const logic::Shot& shot) {
    return models.makeProjectile(shot);
}

std::unique_ptr<logic::Sun> HeadlessFactory::createSun(int id, logic::Vec2 position, float landingY) {
    return models.makeSun(id, position, landingY);
}

std::unique_ptr<logic::LawnMower> HeadlessFactory::createLawnMower(int lane) {
    return models.makeLawnMower(lane);
}

} // namespace headless
