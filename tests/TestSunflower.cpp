#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/model/plants/Sunflower.h"
#include "tests/FakeWorldContext.h"
#include "tests/TestHelpers.h"

using logic::Cell;
using logic::PlantStats;
using logic::Sunflower;
using logic::Vec2;
using tests::almostEqual;
using tests::check;

namespace {

// Simple numbers: first sun after 5 ticks, then every 10 ticks.
PlantStats makeStats(int firstSun, int sunInterval) {
    PlantStats stats;
    stats.cost = 50;
    stats.health = 300;
    stats.firstSun = firstSun;
    stats.sunInterval = sunInterval;
    return stats;
}

Sunflower makeSunflower(int firstSun = 5, int sunInterval = 10) {
    return Sunflower(Vec2{0.4f, 0.2f}, 0.2f, 0.3f, Cell{1, 6}, makeStats(firstSun, sunInterval));
}

void updateTicks(Sunflower& sunflower, tests::FakeWorldContext& context, int ticks) {
    for (int tick = 0; tick < ticks; ++tick) {
        sunflower.update(context);
    }
}

void testNoSunAtStart() {
    tests::FakeWorldContext context;
    Sunflower sunflower = makeSunflower();
    check(context.sunCount == 0, "no sun before any update");
    check(!sunflower.isDead(), "starts alive");
}

// The first sun comes on exactly the firstSun-th update.
void testFirstSun() {
    tests::FakeWorldContext context;
    Sunflower sunflower = makeSunflower(5, 10);
    updateTicks(sunflower, context, 4);
    check(context.sunCount == 0, "no sun after 4 ticks");
    sunflower.update(context);
    check(context.sunCount == 1, "first sun after 5 ticks");
}

// After the first sun, the next ones come every sunInterval ticks (not every firstSun ticks).
void testSunInterval() {
    tests::FakeWorldContext context;
    Sunflower sunflower = makeSunflower(5, 10);
    updateTicks(sunflower, context, 5);  // first sun
    updateTicks(sunflower, context, 9);
    check(context.sunCount == 1, "no second sun 9 ticks after the first");
    sunflower.update(context);
    check(context.sunCount == 2, "second sun 10 ticks after the first");
    updateTicks(sunflower, context, 10);
    check(context.sunCount == 3, "third sun 10 ticks after the second");
}

// Over a long time: 1 + (100 - 5) / 10 = 10 suns in 100 ticks.
void testSunCountOverTime() {
    tests::FakeWorldContext context;
    Sunflower sunflower = makeSunflower(5, 10);
    updateTicks(sunflower, context, 100);
    check(context.sunCount == 10, "10 suns in 100 ticks");
}

// The sun appears on the Sunflower's face: at its x, a fifth of a cell above the middle of its cell.
void testSunPosition() {
    tests::FakeWorldContext context;
    Sunflower sunflower = makeSunflower(5, 10);
    updateTicks(sunflower, context, 5);
    check(almostEqual(context.lastSunPosition.x, 0.4f), "sun at the Sunflower's x");
    check(almostEqual(context.lastSunPosition.y, 0.2f - logic::CELL_HEIGHT * 0.2f),
          "sun a fifth of a cell above the Sunflower's middle (its face)");
}

// An eaten Sunflower makes no more suns (before World removes it).
void testDeadMakesNoSun() {
    tests::FakeWorldContext context;
    Sunflower sunflower = makeSunflower(5, 10);
    updateTicks(sunflower, context, 3);
    sunflower.takeDamage(300);
    check(sunflower.isDead(), "eaten");
    updateTicks(sunflower, context, 100);
    check(context.sunCount == 0, "a dead Sunflower makes no sun");
}

// Making suns doesn't hurt it, and a zombie touching it does nothing special.
void testStaysAliveAndNoExplosion() {
    tests::FakeWorldContext context;
    Sunflower sunflower = makeSunflower(5, 10);
    updateTicks(sunflower, context, 50);
    sunflower.onZombieContact(context);
    check(!sunflower.isDead(), "still alive after making suns");
    check(context.explosionCount == 0, "no explosion");
}

// The subclass passes its own type: no one has to tell it what it is.
void testType() {
    check(makeSunflower().getType() == logic::PlantType::Sunflower, "a Sunflower knows its type");
}

} // namespace

int main() {
    testType();
    testNoSunAtStart();
    testFirstSun();
    testSunInterval();
    testSunCountOverTime();
    testSunPosition();
    testDeadMakesNoSun();
    testStaysAliveAndNoExplosion();
    return tests::result();
}
