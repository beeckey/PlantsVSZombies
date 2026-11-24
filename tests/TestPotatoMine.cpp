#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/model/plants/PotatoMine.h"
#include "tests/FakeWorldContext.h"
#include "tests/TestHelpers.h"

using logic::Cell;
using logic::PlantStats;
using logic::PotatoMine;
using logic::Vec2;
using tests::check;

namespace {

// Simple numbers: armed after 5 ticks, 300 health.
PlantStats makeStats(int armTime) {
    PlantStats stats;
    stats.cost = 25;
    stats.health = 300;
    stats.armTime = armTime;
    return stats;
}

PotatoMine makeMine(int armTime = 5) {
    return PotatoMine(Vec2{0.4f, 0.2f}, 0.2f, 0.3f, Cell{1, 6}, makeStats(armTime));
}

// Updates the mine a number of ticks.
void updateTicks(PotatoMine& mine, tests::FakeWorldContext& context, int ticks) {
    for (int tick = 0; tick < ticks; ++tick) {
        mine.update(context);
    }
}

void testStartsUnarmed() {
    const PotatoMine mine = makeMine();
    check(!mine.isArmed(), "starts unarmed");
    check(!mine.isDead(), "starts alive");
}

// Armed after exactly armTime updates, not one earlier.
void testArmsAfterArmTime() {
    tests::FakeWorldContext context;
    PotatoMine mine = makeMine(5);
    updateTicks(mine, context, 4);
    check(!mine.isArmed(), "not armed after 4 ticks");
    mine.update(context);
    check(mine.isArmed(), "armed after 5 ticks");
}

// Once armed it stays armed (the counter doesn't go below 0).
void testStaysArmed() {
    tests::FakeWorldContext context;
    PotatoMine mine = makeMine(5);
    updateTicks(mine, context, 100);
    check(mine.isArmed(), "still armed after 100 ticks");
    check(!mine.isDead(), "arming alone doesn't kill it");
    check(context.explosionCount == 0, "doesn't explode without a zombie");
}

// An arm time of 0 means armed straight away.
void testArmTimeZero() {
    const PotatoMine mine = makeMine(0);
    check(mine.isArmed(), "armed at once with arm time 0");
}

// Touched while unarmed: nothing happens.
void testContactWhileUnarmed() {
    tests::FakeWorldContext context;
    PotatoMine mine = makeMine(5);
    updateTicks(mine, context, 2);
    mine.onZombieContact(context);
    check(context.explosionCount == 0, "no explosion when unarmed");
    check(!mine.isDead(), "unarmed mine survives the contact");
}

// Unarmed it is just a weak plant: it can be eaten.
void testUnarmedCanBeEaten() {
    PotatoMine mine = makeMine(5);
    mine.takeDamage(250);
    check(!mine.isDead(), "alive with 50 health");
    mine.takeDamage(50);
    check(mine.isDead(), "eaten after 300 damage");
}

// Touched while armed: one explosion in its own cell with radius 0, and the mine is gone.
void testContactWhileArmed() {
    tests::FakeWorldContext context;
    PotatoMine mine = makeMine(5);
    updateTicks(mine, context, 5);
    mine.onZombieContact(context);
    check(context.explosionCount == 1, "explodes once");
    check(context.lastExplosionCenter == (Cell{1, 6}), "explodes in its own cell");
    check(context.lastExplosionRadius == 0, "radius 0: only its own cell");
    check(mine.isDead(), "the mine is gone after exploding");
}

// The subclass passes its own type: no one has to tell it what it is.
void testType() {
    check(makeMine().getType() == logic::PlantType::PotatoMine, "a PotatoMine knows its type");
}

} // namespace

int main() {
    testType();
    testStartsUnarmed();
    testArmsAfterArmTime();
    testStaysArmed();
    testArmTimeZero();
    testContactWhileUnarmed();
    testUnarmedCanBeEaten();
    testContactWhileArmed();
    return tests::result();
}
