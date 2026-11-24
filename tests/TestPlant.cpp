#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/model/Plant.h"
#include "tests/FakeWorldContext.h"
#include "tests/TestHelpers.h"

using logic::Cell;
using logic::PlantStats;
using logic::Vec2;
using tests::almostEqual;
using tests::check;

namespace {

PlantStats makeStats(int health) {
    PlantStats stats;
    stats.health = health;
    return stats;
}

// Plant is abstract (update is pure virtual), so the tests need a small subclass.
class TestPlant : public logic::Plant {
public:
    TestPlant(Cell cell, int health) : Plant(logic::PlantType::WallNut, Vec2{0.1f, -0.4f}, 0.2f, 0.3f, cell, makeStats(health)) {}

    void update(logic::WorldContext& /*context*/) override {}
};

void testConstructor() {
    const TestPlant plant(Cell{2, 4}, 300);
    check(plant.getCell() == Cell{2, 4}, "cell");
    check(plant.getCell().row == 2, "row");
    check(plant.getCell().column == 4, "column");
    check(almostEqual(plant.getPosition().x, 0.1f), "position x");
    check(almostEqual(plant.getPosition().y, -0.4f), "position y");
    check(!plant.isDead(), "starts alive");
}

void testDamage() {
    TestPlant plant(Cell{0, 0}, 300);
    plant.takeDamage(50);
    check(!plant.isDead(), "alive after 50 damage");
    plant.takeDamage(249);
    check(!plant.isDead(), "alive with 1 health");
    plant.takeDamage(1);
    check(plant.isDead(), "dead at exactly 0 health");
}

void testOverkill() {
    TestPlant plant(Cell{0, 0}, 300);
    plant.takeDamage(1000);
    check(plant.isDead(), "dead below 0 health");
}

// A zombie with bite damage 50 needs 6 bites for a plant with 300 health.
void testBites() {
    TestPlant plant(Cell{0, 0}, 300);
    for (int bite = 0; bite < 5; ++bite) {
        plant.takeDamage(50);
    }
    check(!plant.isDead(), "alive after 5 bites");
    plant.takeDamage(50);
    check(plant.isDead(), "dead after 6 bites");
}

// By default a zombie touching the plant does nothing.
void testZombieContactDoesNothing() {
    tests::FakeWorldContext context;
    TestPlant plant(Cell{1, 1}, 300);
    plant.onZombieContact(context);
    check(!plant.isDead(), "still alive after contact");
    check(plant.getCell() == Cell{1, 1}, "still in its cell after contact");
}

} // namespace

int main() {
    testConstructor();
    testDamage();
    testOverkill();
    testBites();
    testZombieContactDoesNothing();
    return tests::result();
}
