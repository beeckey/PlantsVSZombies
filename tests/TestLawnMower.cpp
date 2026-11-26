#include "logic/config/Stats.h"
#include "logic/core/Event.h"
#include "logic/core/Types.h"
#include "logic/model/LawnMower.h"
#include "logic/model/Zombie.h"
#include "tests/FakeWorldContext.h"
#include "tests/RecordingObserver.h"
#include "tests/TestHelpers.h"

#include <memory>

using logic::DeathCause;
using logic::Event;
using logic::EventType;
using logic::LawnMower;
using logic::LawnMowerStats;
using logic::Vec2;
using logic::Zombie;
using logic::ZombieStats;
using tests::almostEqual;
using tests::check;
using tests::RecordingObserver;

namespace {

// A mower in lane 1, just left of the lawn (x = -1.05), driving 0.5 per tick.
LawnMower makeMower() {
    LawnMowerStats stats;
    stats.speed = 0.5f;
    return LawnMower(Vec2{-1.05f, -0.4f}, 0.1f, 0.2f, 1, stats);
}

Zombie makeZombie(int health = 100, int armour = 0) {
    ZombieStats stats;
    stats.health = health;
    stats.armour = armour;
    stats.speed = 0.01f;
    return Zombie(logic::ZombieType::Basic, Vec2{-0.9f, -0.4f}, 0.1f, 0.3f, 1, stats);
}

std::shared_ptr<RecordingObserver> watch(logic::EntityModel& entity) {
    auto observer = std::make_shared<RecordingObserver>();
    entity.addObserver(observer);
    return observer;
}

void updateTicks(LawnMower& mower, tests::FakeWorldContext& context, int ticks) {
    for (int tick = 0; tick < ticks; ++tick) {
        mower.update(context);
    }
}

// WAITING ============================================================================================

void testConstructor() {
    const LawnMower mower = makeMower();
    check(mower.getLane() == 1, "lane");
    check(!mower.isTriggered(), "a new mower waits");
    check(!mower.isDead(), "starts alive");
    check(almostEqual(mower.getPosition().x, -1.05f), "start position");
}

// Not triggered: it doesn't move, doesn't mow, sends nothing.
void testWaitsUntilTriggered() {
    LawnMower mower = makeMower();
    auto observer = watch(mower);
    Zombie zombie = makeZombie();
    tests::FakeWorldContext context;
    context.mowedZombies = {&zombie};
    updateTicks(mower, context, 10);

    check(almostEqual(mower.getPosition().x, -1.05f), "a waiting mower stays put");
    check(!zombie.isDead(), "a waiting mower kills nothing, even when it touches a zombie");
    check(observer->received.empty(), "a waiting mower sends nothing");
}

// TRIGGER ============================================================================================

void testTrigger() {
    LawnMower mower = makeMower();
    auto observer = watch(mower);
    mower.trigger();

    check(mower.isTriggered(), "triggered");
    check(observer->count(EventType::MowerTriggered) == 1, "MowerTriggered sent");
    const Event& event = observer->first(EventType::MowerTriggered);
    check(event.identifier == "LawnMower" && event.lane == 1, "MowerTriggered: identifier and lane (for the trace)");
}

// A mower is used only once: triggering it again doesn't count again (no double -500).
void testTriggerOnce() {
    LawnMower mower = makeMower();
    auto observer = watch(mower);
    mower.trigger();
    mower.trigger();
    check(observer->count(EventType::MowerTriggered) == 1, "triggered twice: one MowerTriggered");
}

// DRIVING ============================================================================================

void testDrives() {
    LawnMower mower = makeMower();
    auto observer = watch(mower);
    tests::FakeWorldContext context;
    mower.trigger();
    updateTicks(mower, context, 2);

    check(almostEqual(mower.getPosition().x, -0.05f), "2 ticks: -1.05 + 2 * 0.5");
    check(almostEqual(mower.getPosition().y, -0.4f), "y doesn't change");
    check(observer->count(EventType::Moved) == 2, "one Moved per tick");
    check(almostEqual(observer->received.back().x, -0.05f), "Moved: the new position");
}

// It kills every zombie it touches, with cause LawnMower (so: no reward).
void testKillsZombies() {
    LawnMower mower = makeMower();
    Zombie first = makeZombie();
    Zombie second = makeZombie();
    auto firstObserver = watch(first);
    tests::FakeWorldContext context;
    context.mowedZombies = {&first, &second};
    mower.trigger();
    mower.update(context);

    check(first.isDead() && second.isDead(), "both zombies it touches are dead (not just the first)");
    check(firstObserver->count(EventType::Died) == 1, "the zombie sends Died");
    check(firstObserver->first(EventType::Died).cause == DeathCause::LawnMower, "cause LawnMower: no reward");
}

// Health and armour don't matter (the assignment).
void testKillsRegardlessOfArmour() {
    LawnMower mower = makeMower();
    Zombie bucket = makeZombie(1000, 1000);
    tests::FakeWorldContext context;
    context.mowedZombies = {&bucket};
    mower.trigger();
    mower.update(context);
    check(bucket.isDead(), "a zombie with lots of health and armour dies too");
}

// A zombie that is already dead (killed by a pea earlier) keeps its first cause.
void testAlreadyDeadZombie() {
    LawnMower mower = makeMower();
    Zombie zombie = makeZombie();
    auto observer = watch(zombie);
    zombie.kill(DeathCause::Plant);
    tests::FakeWorldContext context;
    context.mowedZombies = {&zombie};
    mower.trigger();
    mower.update(context);

    check(observer->count(EventType::Died) == 1, "no second Died");
    check(observer->first(EventType::Died).cause == DeathCause::Plant, "the plant's kill still counts (reward)");
}

// LEAVING THE LAWN ===================================================================================

// Gone once its left edge is past x = 1; Moved first, Died last, then nothing.
void testLeavesTheLawn() {
    LawnMower mower = makeMower();
    auto observer = watch(mower);
    tests::FakeWorldContext context;
    mower.trigger();
    updateTicks(mower, context, 4); // x = 0.95: left edge 0.9, still on the lawn
    check(!mower.isDead(), "x 0.95: still on the lawn");

    mower.update(context); // x = 1.45: left edge 1.4
    check(mower.isDead(), "x 1.45: gone");
    check(observer->count(EventType::Died) == 1, "one Died");
    check(observer->received.back().type == EventType::Died, "Died is the last event");

    const auto eventsAtDeath = observer->received.size();
    updateTicks(mower, context, 3);
    mower.trigger();
    check(observer->received.size() == eventsAtDeath, "a gone mower sends nothing anymore");
}

// On the tick it leaves the lawn it doesn't mow anymore.
void testNoMowingOffTheLawn() {
    LawnMower mower = makeMower();
    tests::FakeWorldContext context;
    mower.trigger();
    updateTicks(mower, context, 4);

    Zombie zombie = makeZombie();
    context.mowedZombies = {&zombie};
    mower.update(context); // leaves the lawn this tick
    check(!zombie.isDead(), "a mower that left the lawn kills nothing");
}

} // namespace

int main() {
    testConstructor();
    testWaitsUntilTriggered();
    testTrigger();
    testTriggerOnce();
    testDrives();
    testKillsZombies();
    testKillsRegardlessOfArmour();
    testAlreadyDeadZombie();
    testLeavesTheLawn();
    testNoMowingOffTheLawn();
    return tests::result();
}
