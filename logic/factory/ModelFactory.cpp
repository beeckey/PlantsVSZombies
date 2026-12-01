#include "logic/factory/ModelFactory.h"
#include "logic/model/LawnMower.h"
#include "logic/model/Projectile.h"
#include "logic/model/Sun.h"
#include "logic/model/Zombie.h"
#include "logic/model/plants/CherryBomb.h"
#include "logic/model/plants/Peashooter.h"
#include "logic/model/plants/PotatoMine.h"
#include "logic/model/plants/SnowPea.h"
#include "logic/model/plants/Sunflower.h"
#include "logic/model/plants/Torchwood.h"
#include "logic/model/plants/WallNut.h"
#include "logic/model/zombies/NewspaperZombie.h"
#include "logic/model/zombies/PoleVaultingZombie.h"
#include "logic/world/Lawn.h"

namespace logic {

namespace {
    // Hitboxes in world units: when entities touch. Not how big the sprite is drawn.
    constexpr float PLANT_WIDTH = CELL_WIDTH * 0.8f;
    constexpr float PLANT_HEIGHT = CELL_HEIGHT * 0.8f;
    constexpr float ZOMBIE_WIDTH = CELL_WIDTH * 0.5f;
    constexpr float ZOMBIE_HEIGHT = CELL_HEIGHT * 0.8f;
    constexpr float PROJECTILE_SIZE = CELL_WIDTH * 0.15f;   // a pea is round: width = height
    constexpr float SUN_SIZE = CELL_WIDTH * 0.5f;
    constexpr float MOWER_WIDTH = CELL_WIDTH * 0.6f;
    constexpr float MOWER_HEIGHT = CELL_HEIGHT * 0.6f;
} // namespace

ModelFactory::ModelFactory(std::shared_ptr<const Stats> stats) : stats{std::move(stats)}{
}

std::unique_ptr<Plant> ModelFactory::makePlant(PlantType type, Cell cell) const {
    const Vec2 position = Lawn::cellToWorld(cell);
    const PlantStats& plantStats = stats -> plants.at(type);
    switch (type) {
        case PlantType::CherryBomb:
            return std::make_unique<CherryBomb>(position, PLANT_WIDTH, PLANT_HEIGHT, cell, plantStats);
        case PlantType::Peashooter:
            return std::make_unique<Peashooter>(position, PLANT_WIDTH, PLANT_HEIGHT, cell, plantStats);
        case PlantType::PotatoMine:
            return std::make_unique<PotatoMine>(position, PLANT_WIDTH, PLANT_HEIGHT, cell, plantStats);
        case PlantType::SnowPea:
            return std::make_unique<SnowPea>(position, PLANT_WIDTH, PLANT_HEIGHT, cell, plantStats);
        case PlantType::Sunflower:
            return std::make_unique<Sunflower>(position, PLANT_WIDTH, PLANT_HEIGHT, cell, plantStats);
        case PlantType::Torchwood:
            return std::make_unique<Torchwood>(position, PLANT_WIDTH, PLANT_HEIGHT, cell, plantStats);
        case PlantType::WallNut:
            return std::make_unique<WallNut>(position, PLANT_WIDTH, PLANT_HEIGHT, cell, plantStats);
    }
    return nullptr;
}

std::unique_ptr<Zombie> ModelFactory::makeZombie(ZombieType type, int lane) const {
    const Vec2 position {1.0f + ZOMBIE_WIDTH / 2, Lawn::cellToWorld(Cell{lane, 0}).y};
    const ZombieStats& zombieStats = stats -> zombies.at(type);

    switch (type) {
        case ZombieType::PoleVaulting:
            return std::make_unique<PoleVaultingZombie>(position, ZOMBIE_WIDTH, ZOMBIE_HEIGHT, lane, zombieStats);
        case ZombieType::Basic:
        case ZombieType::Conehead:
        case ZombieType::Buckethead:
            return std::make_unique<Zombie>(type, position, ZOMBIE_WIDTH, ZOMBIE_HEIGHT, lane, zombieStats);
        case ZombieType::Newspaper:
            return std::make_unique<NewspaperZombie>(position, ZOMBIE_WIDTH, ZOMBIE_HEIGHT, lane, zombieStats);
    }
    return nullptr;
}

std::unique_ptr<Projectile> ModelFactory::makeProjectile(const Shot& shot) const {
    const ProjectileStats& projectileStats = stats -> projectile;
    return std::make_unique<Projectile>(shot.position, PROJECTILE_SIZE, PROJECTILE_SIZE, shot, projectileStats);
}

std::unique_ptr<Sun> ModelFactory::makeSun(int id, Vec2 position, float landingY) const {
    return std::make_unique<Sun>(id, position, SUN_SIZE, SUN_SIZE, landingY, stats->sun);
}

std::unique_ptr<LawnMower> ModelFactory::makeLawnMower(int lane) const {
    const Vec2 position {-1.0f - MOWER_WIDTH / 2, Lawn::cellToWorld(Cell{lane, 0}).y};
    return std::make_unique<LawnMower>(position, MOWER_WIDTH, MOWER_HEIGHT, lane, stats->lawnMower);
}

} // namespace logic
