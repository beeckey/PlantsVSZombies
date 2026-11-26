#include "logic/config/ConfigLoader.h"
#include "logic/core/Types.h"
#include "logic/factory/ModelFactory.h"
#include "logic/model/LawnMower.h"
#include "logic/model/Plant.h"
#include "logic/model/Projectile.h"
#include "logic/model/Sun.h"
#include "logic/model/Zombie.h"
#include "logic/world/Lawn.h"
#include "tests/TestHelpers.h"

#include <exception>
#include <memory>
#include <string>

using logic::Cell;
using logic::Lawn;
using logic::ModelFactory;
using logic::PlantType;
using logic::Vec2;
using logic::ZombieType;
using tests::almostEqual;
using tests::check;

namespace {

// The real stats (ctest runs this test from the project root), shared like the game does.
std::shared_ptr<const logic::Stats> loadStats() {
    return std::make_shared<const logic::Stats>(logic::ConfigLoader::loadStats("config/stats.json"));
}

// PLANTS ===========================================================================================

// Every PlantType becomes a plant of that type: the switch has a case for each one.
void testEveryPlantType(const ModelFactory& factory) {
    for (const logic::PlantName& entry : logic::plantNames) {
        const std::unique_ptr<logic::Plant> plant = factory.makePlant(entry.type, Cell{1, 2});
        check(plant != nullptr, std::string(entry.name) + ": made");
        if (plant) {
            check(plant->getType() == entry.type, std::string(entry.name) + ": the right type");
        }
    }
}

// A plant stands in the centre of its cell, knows its cell, and fits inside the cell.
void testPlantPlacement(const ModelFactory& factory) {
    const Cell cell{3, 7};
    const std::unique_ptr<logic::Plant> plant = factory.makePlant(PlantType::Peashooter, cell);
    const Vec2 centre = Lawn::cellToWorld(cell);
    check(almostEqual(plant->getPosition().x, centre.x) && almostEqual(plant->getPosition().y, centre.y),
          "a plant stands in the centre of its cell");
    check(plant->getCell() == cell, "and knows its cell");
    const logic::Rect hitbox = plant->getHitbox();
    check(hitbox.width > 0.0f && hitbox.width <= logic::CELL_WIDTH, "a plant is not wider than a cell");
    check(hitbox.height > 0.0f && hitbox.height <= logic::CELL_HEIGHT, "a plant is not higher than a cell");
    check(!plant->isDead(), "a new plant is alive");
}

// ZOMBIES ==========================================================================================

void testEveryZombieType(const ModelFactory& factory) {
    for (const logic::ZombieName& entry : logic::zombieNames) {
        const std::unique_ptr<logic::Zombie> zombie = factory.makeZombie(entry.type, 2);
        check(zombie != nullptr, std::string(entry.name) + ": made");
        if (zombie) {
            check(zombie->getType() == entry.type, std::string(entry.name) + ": the right type");
            check(zombie->getLane() == 2, std::string(entry.name) + ": in the lane it was asked for");
        }
    }
}

// A zombie starts just right of the lawn, in the middle of its row, and walks in from there.
void testZombieStart(const ModelFactory& factory) {
    const std::unique_ptr<logic::Zombie> zombie = factory.makeZombie(ZombieType::Basic, 4);
    const logic::Rect hitbox = zombie->getHitbox();
    check(almostEqual(hitbox.left(), 1.0f), "the zombie's left edge is exactly on the right edge of the lawn");
    check(almostEqual(zombie->getPosition().y, Lawn::cellToWorld(Cell{4, 0}).y), "in the middle of row 4");
    check(zombie->getStateName() == "Walking", "a new zombie walks");
}

// The stats of its own type: a Buckethead bites like the config says.
void testZombieStats(const ModelFactory& factory, const logic::Stats& stats) {
    const std::unique_ptr<logic::Zombie> bucket = factory.makeZombie(ZombieType::Buckethead, 0);
    check(bucket->getBiteDamage() == stats.zombies.at(ZombieType::Buckethead).biteDamage, "the Buckethead's own stats");
}

// THE REST =========================================================================================

void testProjectile(const ModelFactory& factory) {
    logic::Shot shot;
    shot.position = Vec2{-0.3f, 0.4f};
    shot.lane = 3;
    shot.damage = 20;
    shot.type = logic::ProjectileType::Frozen;
    const std::unique_ptr<logic::Projectile> pea = factory.makeProjectile(shot);
    check(almostEqual(pea->getPosition().x, -0.3f) && almostEqual(pea->getPosition().y, 0.4f),
          "a pea starts where the shot says");
    check(pea->getLane() == 3 && pea->getDamage() == 20 && pea->getType() == logic::ProjectileType::Frozen,
          "with the shot's lane, damage and kind");
    check(pea->getHitbox().width > 0.0f, "a pea has a size");
}

void testSun(const ModelFactory& factory, const logic::Stats& stats) {
    const std::unique_ptr<logic::Sun> sun = factory.makeSun(7, Vec2{0.1f, -1.0f}, 0.2f);
    check(sun->getId() == 7, "the sun gets the id from the World");
    check(sun->getValue() == stats.sun.value, "and the value from the config");
    check(almostEqual(sun->getPosition().y, -1.0f) && !sun->isLanded(), "it starts where it was asked, still falling");
}

// A mower waits just left of the lawn, in the middle of its row.
void testLawnMower(const ModelFactory& factory) {
    const std::unique_ptr<logic::LawnMower> mower = factory.makeLawnMower(1);
    check(mower->getLane() == 1, "the mower's lane");
    check(almostEqual(mower->getHitbox().right(), -1.0f), "its right edge is exactly on the left edge of the lawn");
    check(almostEqual(mower->getPosition().y, Lawn::cellToWorld(Cell{1, 0}).y), "in the middle of row 1");
    check(!mower->isTriggered(), "a new mower waits");
}

} // namespace

int main() {
    std::shared_ptr<const logic::Stats> stats;
    try {
        stats = loadStats();
    } catch (const std::exception& error) {
        check(false, std::string("loading config/stats.json: ") + error.what());
        return tests::result();
    }
    const ModelFactory factory{stats};

    testEveryPlantType(factory);
    testPlantPlacement(factory);
    testEveryZombieType(factory);
    testZombieStart(factory);
    testZombieStats(factory, *stats);
    testProjectile(factory);
    testSun(factory, *stats);
    testLawnMower(factory);
    return tests::result();
}
