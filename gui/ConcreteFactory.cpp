#include "gui/ConcreteFactory.h"
#include "logic/model/LawnMower.h"
#include "logic/model/Plant.h"
#include "logic/model/Projectile.h"
#include "logic/model/Sun.h"
#include "logic/model/Zombie.h"

namespace gui {

ConcreteFactory::ConcreteFactory(std::shared_ptr<const logic::Stats> stats, const TextureAtlas& atlas) : models{std::move(stats)},
    atlas{atlas} {
}

std::unique_ptr<logic::Plant> ConcreteFactory::createPlant(logic::PlantType type, logic::Cell cell) {
    return models.makePlant(type, cell);
}

std::unique_ptr<logic::Zombie> ConcreteFactory::createZombie(logic::ZombieType type, int lane) {
    return models.makeZombie(type, lane);
}

std::unique_ptr<logic::Projectile> ConcreteFactory::createProjectile(const logic::Shot& shot) {
    return models.makeProjectile(shot);
}

std::unique_ptr<logic::Sun> ConcreteFactory::createSun(int id, logic::Vec2 position, float landingY) {
    return models.makeSun(id, position, landingY);;
}

std::unique_ptr<logic::LawnMower> ConcreteFactory::createLawnMower(int lane) {
    return models.makeLawnMower(lane);
}

} // namespace gui
