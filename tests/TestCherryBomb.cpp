#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/model/plants/CherryBomb.h"
#include "tests/FakeWorldContext.h"
#include "tests/TestHelpers.h"

using logic::Cell;
using logic::CherryBomb;
using logic::PlantStats;
using logic::Vec2;
using tests::check;

namespace {

// Simple numbers: explodes after 5 ticks, 300 health.
PlantStats makeStats(int fuseTime) {
    PlantStats stats;
    stats.cost = 150;
    stats.health = 300;
    stats.fuseTime = fuseTime;
    return stats;
}

CherryBomb makeBomb(int fuseTime = 5) {
    return CherryBomb(Vec2{0.4f, 0.2f}, 0.2f, 0.3f, Cell{2, 4}, makeStats(fuseTime));
}

void updateTicks(CherryBomb& bomb, tests::FakeWorldContext& context, int ticks) {
    for (int tick = 0; tick < ticks; ++tick) {
        bomb.update(context);
    }
}

void testStartsAlive() {
    const CherryBomb bomb = makeBomb();
    check(!bomb.isDead(), "starts alive");
    check(bomb.getCell() == (Cell{2, 4}), "cell");
}

// Explodes on exactly the fuseTime-th update, like the Potato Mine arms on the armTime-th.
void testExplodesAfterFuseTime() {
    tests::FakeWorldContext context;
    CherryBomb bomb = makeBomb(5);
    updateTicks(bomb, context, 4);
    check(context.explosionCount == 0, "no explosion after 4 ticks");
    check(!bomb.isDead(), "alive after 4 ticks");

    bomb.update(context);
    check(context.explosionCount == 1, "explodes after 5 ticks");
    check(bomb.isDead(), "gone after exploding");
}

// The explosion covers the 3x3 cells around its own cell: radius 1.
void testExplosionArea() {
    tests::FakeWorldContext context;
    CherryBomb bomb = makeBomb(5);
    updateTicks(bomb, context, 5);
    check(context.lastExplosionCenter == (Cell{2, 4}), "explodes around its own cell");
    check(context.lastExplosionRadius == 1, "radius 1: the 3x3 around it");
}

// Updated again after exploding (before World removes it): no second explosion.
void testExplodesOnlyOnce() {
    tests::FakeWorldContext context;
    CherryBomb bomb = makeBomb(5);
    updateTicks(bomb, context, 100);
    check(context.explosionCount == 1, "only one explosion");
}

// Needs no zombie: a zombie touching it does nothing (it explodes by itself).
void testContactDoesNothing() {
    tests::FakeWorldContext context;
    CherryBomb bomb = makeBomb(5);
    bomb.onZombieContact(context);
    check(context.explosionCount == 0, "contact doesn't make it explode");
    check(!bomb.isDead(), "alive after contact");
}

// A fuse of 0 explodes on the first update.
void testFuseZero() {
    tests::FakeWorldContext context;
    CherryBomb bomb = makeBomb(0);
    bomb.update(context);
    check(context.explosionCount == 1, "fuse 0: explodes on the first update");
}

// The subclass passes its own type: no one has to tell it what it is.
void testType() {
    check(makeBomb().getType() == logic::PlantType::CherryBomb, "a CherryBomb knows its type");
}

} // namespace

int main() {
    testType();
    testStartsAlive();
    testExplodesAfterFuseTime();
    testExplosionArea();
    testExplodesOnlyOnce();
    testContactDoesNothing();
    testFuseZero();
    return tests::result();
}
