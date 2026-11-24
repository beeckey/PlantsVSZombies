#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/model/plants/WallNut.h"
#include "tests/FakeWorldContext.h"
#include "tests/TestHelpers.h"

using logic::Cell;
using logic::PlantStats;
using logic::Vec2;
using logic::WallNut;
using tests::almostEqual;
using tests::check;

namespace {

// Simple numbers: 4000 health, like in config/stats.json.
PlantStats makeStats() {
    PlantStats stats;
    stats.cost = 50;
    stats.cooldown = 1800;
    stats.health = 4000;
    return stats;
}

WallNut makeWallNut() {
    return WallNut(Vec2{0.4f, 0.2f}, 0.2f, 0.3f, Cell{1, 6}, makeStats());
}

void testConstructor() {
    const WallNut wallNut = makeWallNut();
    check(wallNut.getCell() == (Cell{1, 6}), "cell");
    check(almostEqual(wallNut.getPosition().x, 0.4f), "position");
    check(!wallNut.isDead(), "starts alive");
}

// Updating does nothing: it doesn't move, doesn't die and doesn't explode.
void testUpdateDoesNothing() {
    tests::FakeWorldContext context;
    WallNut wallNut = makeWallNut();
    for (int tick = 0; tick < 1000; ++tick) {
        wallNut.update(context);
    }
    check(!wallNut.isDead(), "still alive after 1000 updates");
    check(almostEqual(wallNut.getPosition().x, 0.4f), "doesn't move");
    check(context.explosionCount == 0, "no explosion");
}

// It only blocks: 80 bites of 50 to get through 4000 health.
void testTakesManyBites() {
    WallNut wallNut = makeWallNut();
    for (int bite = 0; bite < 79; ++bite) {
        wallNut.takeDamage(50);
    }
    check(!wallNut.isDead(), "alive after 79 bites (50 health left)");
    wallNut.takeDamage(50);
    check(wallNut.isDead(), "dead after 80 bites");
}

// A zombie touching it changes nothing (the default onZombieContact).
void testZombieContactDoesNothing() {
    tests::FakeWorldContext context;
    WallNut wallNut = makeWallNut();
    wallNut.onZombieContact(context);
    check(!wallNut.isDead(), "alive after contact");
    check(context.explosionCount == 0, "no explosion on contact");
}

// The subclass passes its own type: no one has to tell it what it is.
void testType() {
    check(makeWallNut().getType() == logic::PlantType::WallNut, "a WallNut knows its type");
}

} // namespace

int main() {
    testType();
    testConstructor();
    testUpdateDoesNothing();
    testTakesManyBites();
    testZombieContactDoesNothing();
    return tests::result();
}
