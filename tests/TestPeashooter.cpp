#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/model/plants/Peashooter.h"
#include "tests/FakeWorldContext.h"
#include "tests/TestHelpers.h"

using logic::Cell;
using logic::Peashooter;
using logic::PlantStats;
using logic::ProjectileType;
using logic::Vec2;
using tests::almostEqual;
using tests::check;

namespace {

// Simple numbers: 20 damage, a pea every 5 ticks (while a zombie is ahead).
PlantStats makeStats() {
    PlantStats stats;
    stats.cost = 100;
    stats.health = 300;
    stats.damage = 20;
    stats.fireInterval = 5;
    return stats;
}

Peashooter makePeashooter() {
    return Peashooter(Vec2{0.4f, 0.2f}, 0.2f, 0.3f, Cell{3, 2}, makeStats());
}

void updateTicks(Peashooter& peashooter, tests::FakeWorldContext& context, int ticks) {
    for (int tick = 0; tick < ticks; ++tick) {
        peashooter.update(context);
    }
}

// Without a zombie ahead it never shoots.
void testNoZombieNoShot() {
    tests::FakeWorldContext context;
    Peashooter peashooter = makePeashooter();
    updateTicks(peashooter, context, 100);
    check(context.shotCount == 0, "no shot without a zombie");
}

// It asks for a zombie in its own lane, from its own x.
void testAsksOwnLane() {
    tests::FakeWorldContext context;
    Peashooter peashooter = makePeashooter();
    peashooter.update(context);
    check(context.lastAskedLane == 3, "asks about its own lane (cell row)");
    check(almostEqual(context.lastAskedX, 0.4f), "asks from its own x");
}

// With a zombie ahead: the first pea after exactly fireInterval ticks, then every fireInterval.
void testShootsEveryInterval() {
    tests::FakeWorldContext context;
    context.zombieAhead = true;
    Peashooter peashooter = makePeashooter();
    updateTicks(peashooter, context, 4);
    check(context.shotCount == 0, "no pea after 4 ticks");
    peashooter.update(context);
    check(context.shotCount == 1, "first pea after 5 ticks");
    updateTicks(peashooter, context, 4);
    check(context.shotCount == 1, "no second pea 4 ticks later");
    peashooter.update(context);
    check(context.shotCount == 2, "second pea 5 ticks after the first");
    updateTicks(peashooter, context, 40);
    check(context.shotCount == 10, "10 peas in 50 ticks");
}

// The chosen rule: the timer only counts while a zombie is ahead, and pauses (doesn't reset) without one.
void testTimerPausesWithoutZombie() {
    tests::FakeWorldContext context;
    Peashooter peashooter = makePeashooter();

    context.zombieAhead = true;
    updateTicks(peashooter, context, 3);   // 2 ticks left
    context.zombieAhead = false;
    updateTicks(peashooter, context, 100); // paused
    check(context.shotCount == 0, "no pea while there is no zombie");

    context.zombieAhead = true;
    peashooter.update(context);
    check(context.shotCount == 0, "1 tick left after the pause");
    peashooter.update(context);
    check(context.shotCount == 1, "pea after the remaining 2 ticks (the timer was paused, not reset)");
}

// The pea: from the Peashooter's position, in its lane, with its damage, normal and without slow.
void testNormalShot() {
    tests::FakeWorldContext context;
    context.zombieAhead = true;
    Peashooter peashooter = makePeashooter();
    updateTicks(peashooter, context, 5);
    const logic::Shot& shot = context.lastShot;
    check(almostEqual(shot.position.x, 0.4f) && almostEqual(shot.position.y, 0.2f), "pea starts at the Peashooter");
    check(shot.lane == 3, "pea in the Peashooter's lane");
    check(shot.damage == 20, "pea damage from the stats");
    check(shot.type == ProjectileType::Normal, "normal pea");
    check(almostEqual(shot.slowFactor, 1.0f), "no slow (factor 1)");
    check(shot.slowDuration == 0, "no slow (duration 0)");
}

// An eaten Peashooter doesn't shoot any more (before World removes it).
void testDeadDoesNotShoot() {
    tests::FakeWorldContext context;
    context.zombieAhead = true;
    Peashooter peashooter = makePeashooter();
    peashooter.takeDamage(300);
    updateTicks(peashooter, context, 100);
    check(context.shotCount == 0, "a dead Peashooter doesn't shoot");
}

// The subclass passes its own type: no one has to tell it what it is.
void testType() {
    check(makePeashooter().getType() == logic::PlantType::Peashooter, "a Peashooter (through ShooterPlant) knows its type");
}

} // namespace

int main() {
    testType();
    testNoZombieNoShot();
    testAsksOwnLane();
    testShootsEveryInterval();
    testTimerPausesWithoutZombie();
    testNormalShot();
    testDeadDoesNotShoot();
    return tests::result();
}
