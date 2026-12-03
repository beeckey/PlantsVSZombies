#include "gui/ConcreteFactory.h"
#include "gui/views/LawnMowerView.h"
#include "gui/views/PlantView.h"
#include "gui/views/ProjectileView.h"
#include "gui/views/SunView.h"
#include "gui/views/ZombieView.h"
#include "logic/model/LawnMower.h"
#include "logic/model/Plant.h"
#include "logic/model/Projectile.h"
#include "logic/model/Sun.h"
#include "logic/model/Zombie.h"

namespace gui {

// TODO: stats{std::move(stats)}, models{this->stats} (the member: the parameter is moved away)
ConcreteFactory::ConcreteFactory(std::shared_ptr<const logic::Stats> stats, const TextureAtlas& atlas,
    ViewCallback onViewCreated) : stats{std::move(stats)}, models{this -> stats},
    atlas{atlas}, onViewCreated{std::move(onViewCreated)} {
}

// TODO: the PlantView also gets stats->plants.at(type).health
std::unique_ptr<logic::Plant> ConcreteFactory::createPlant(logic::PlantType type, logic::Cell cell) {
    std::unique_ptr<logic::Plant> plant = models.makePlant(type, cell);
    auto view = std::make_shared<PlantView>(atlas, plant -> getPosition(), cell, type, stats->plants.at(type).health);
    plant->addObserver(view);
    onViewCreated(view);
    return plant;
}

// TODO: the ZombieView also gets stats->zombies.at(type).armour
std::unique_ptr<logic::Zombie> ConcreteFactory::createZombie(logic::ZombieType type, int lane) {
    std::unique_ptr<logic::Zombie> zombie = models.makeZombie(type, lane);
    auto view = std::make_shared<ZombieView>(atlas, zombie->getPosition(), lane, type, stats->zombies.at(type).armour);
    zombie->addObserver(view);
    onViewCreated(view);
    return zombie;
}

std::unique_ptr<logic::Projectile> ConcreteFactory::createProjectile(const logic::Shot& shot) {
    std::unique_ptr<logic::Projectile> projectile = models.makeProjectile(shot);
    auto view = std::make_shared<ProjectileView>(atlas, projectile -> getPosition(), shot.lane, shot.type);
    projectile->addObserver(view);
    onViewCreated(view);
    return projectile;
}


std::unique_ptr<logic::Sun> ConcreteFactory::createSun(int id, logic::Vec2 position, float landingY) {
    std::unique_ptr<logic::Sun> sun = models.makeSun(id, position, landingY);
    auto view = std::make_shared<SunView>(atlas, sun -> getPosition());
    sun->addObserver(view);
    onViewCreated(view);
    return sun;
}

std::unique_ptr<logic::LawnMower> ConcreteFactory::createLawnMower(int lane) {
    std::unique_ptr<logic::LawnMower> mower = models.makeLawnMower(lane);
    auto view = std::make_shared<LawnMowerView>(atlas, mower -> getPosition(), lane);
    mower -> addObserver(view);
    onViewCreated(view);
    return mower;
}

} // namespace gui
