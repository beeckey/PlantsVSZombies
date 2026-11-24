#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/model/plants/SnowPea.h"
#include "tests/FakeWorldContext.h"
#include "tests/TestHelpers.h"

using logic::Cell;
using logic::PlantStats;
using logic::ProjectileType;
using logic::SnowPea;
using logic::Vec2;
using tests::almostEqual;
using tests::check;

namespace {

// Simple numbers: 20 damage, a pea every 5 ticks, slows to half speed for 30 ticks.
PlantStats makeStats() {
    PlantStats stats;
    stats.cost = 175;
    stats.health = 300;
    stats.damage = 20;
    stats.fireInterval = 5;
    stats.slowFactor = 0.5f;
    stats.slowDuration = 30;
    return stats;
}

SnowPea makeSnowPea() {
    return SnowPea(Vec2{0.4f, 0.2f}, 0.2f, 0.3f, Cell{0, 1}, makeStats());
}

void updateTicks(SnowPea& snowPea, tests::FakeWorldContext& context, int ticks) {
    for (int tick = 0; tick < ticks; ++tick) {
        snowPea.update(context);
    }
}

// Same timer as the Peashooter (it comes from ShooterPlant).
void testSharesShooterTimer() {
    tests::FakeWorldContext context;
    SnowPea snowPea = makeSnowPea();
    updateTicks(snowPea, context, 50);
    check(context.shotCount == 0, "no shot without a zombie");

    context.zombieAhead = true;
    updateTicks(snowPea, context, 4);
    check(context.shotCount == 0, "no pea after 4 ticks");
    snowPea.update(context);
    check(context.shotCount == 1, "first pea after 5 ticks");
}

// The frozen pea: the common part (position, lane, damage) plus the slow.
void testFrozenShot() {
    tests::FakeWorldContext context;
    context.zombieAhead = true;
    SnowPea snowPea = makeSnowPea();
    updateTicks(snowPea, context, 5);
    const logic::Shot& shot = context.lastShot;
    check(shot.type == ProjectileType::Frozen, "frozen pea");
    check(almostEqual(shot.slowFactor, 0.5f), "carries the slow factor");
    check(shot.slowDuration == 30, "carries the slow duration");
    check(shot.damage == 20, "pea damage from the stats");
    check(shot.lane == 0, "pea in the SnowPea's lane");
    check(almostEqual(shot.position.x, 0.4f) && almostEqual(shot.position.y, 0.2f), "pea starts at the SnowPea");
}

// Every pea is the same frozen pea.
void testEveryShotFrozen() {
    tests::FakeWorldContext context;
    context.zombieAhead = true;
    SnowPea snowPea = makeSnowPea();
    updateTicks(snowPea, context, 50);
    check(context.shotCount == 10, "10 peas in 50 ticks");
    check(context.lastShot.type == ProjectileType::Frozen, "the 10th pea is frozen too");
    check(context.lastShot.slowDuration == 30, "the 10th pea carries the slow too");
}

// The subclass passes its own type: no one has to tell it what it is.
void testType() {
    check(makeSnowPea().getType() == logic::PlantType::SnowPea, "a SnowPea (through ShooterPlant) knows its type");
}

} // namespace

int main() {
    testType();
    testSharesShooterTimer();
    testFrozenShot();
    testEveryShotFrozen();
    return tests::result();
}
