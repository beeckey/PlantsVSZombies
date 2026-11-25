#include "logic/config/Stats.h"
#include "logic/core/Event.h"
#include "logic/core/Types.h"
#include "logic/model/Projectile.h"
#include "logic/model/Zombie.h"
#include "logic/model/plants/Torchwood.h"
#include "tests/FakeWorldContext.h"
#include "tests/RecordingObserver.h"
#include "tests/TestHelpers.h"

#include <memory>

using logic::Cell;
using logic::Event;
using logic::EventType;
using logic::Projectile;
using logic::ProjectileStats;
using logic::ProjectileType;
using logic::Shot;
using logic::Vec2;
using logic::Zombie;
using logic::ZombieStats;
using tests::almostEqual;
using tests::check;
using tests::RecordingObserver;

namespace {

// A pea in lane 2 at x 0.0, flying 0.1 per tick, 20 damage.
Projectile makePea(ProjectileType type) {
    Shot shot;
    shot.position = Vec2{0.0f, 0.2f};
    shot.lane = 2;
    shot.damage = 20;
    shot.type = type;
    if (type == ProjectileType::Frozen) {
        shot.slowFactor = 0.5f;
        shot.slowDuration = 30;
    }
    ProjectileStats stats;
    stats.speed = 0.1f;
    return Projectile(shot.position, 0.05f, 0.05f, shot, stats);
}

std::shared_ptr<RecordingObserver> watch(Projectile& pea) {
    auto observer = std::make_shared<RecordingObserver>();
    pea.addObserver(observer);
    return observer;
}

Zombie makeZombie() {
    ZombieStats stats;
    stats.health = 100;
    stats.speed = 0.01f;
    return Zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, stats);
}

logic::Torchwood makeTorchwood() {
    logic::PlantStats stats;
    stats.health = 300;
    stats.damageMultiplier = 2.0f;
    return logic::Torchwood(Vec2{0.2f, 0.2f}, 0.2f, 0.3f, Cell{2, 4}, stats);
}

// NAMES ==============================================================================================

void testProjectileNames() {
    check(logic::projectileName(ProjectileType::Normal) == "Normal", "Normal");
    check(logic::projectileName(ProjectileType::Frozen) == "Frozen", "Frozen");
    check(logic::projectileName(ProjectileType::Fire) == "Fire", "Fire");
}

// MOVED ==============================================================================================

// One Moved per tick, with the NEW position, its kind and lane. No value needed: x and y say it all.
void testMovedEvent() {
    Projectile pea = makePea(ProjectileType::Normal);
    auto observer = watch(pea);
    tests::FakeWorldContext context;
    pea.update(context);
    pea.update(context);

    check(observer->count(EventType::Moved) == 2, "one Moved per tick");
    const Event& last = observer->received.back();
    check(almostEqual(last.x, 0.2f) && almostEqual(last.y, 0.2f), "Moved: the new position");
    check(last.identifier == "Normal" && last.lane == 2, "Moved: its kind and lane");
}

void testFrozenIdentifier() {
    Projectile pea = makePea(ProjectileType::Frozen);
    auto observer = watch(pea);
    tests::FakeWorldContext context;
    pea.update(context);
    check(observer->first(EventType::Moved).identifier == "Frozen", "a frozen pea says \"Frozen\"");
}

// DIED ===============================================================================================

// Leaving the lawn: Moved on its last tick, then Died once, then nothing.
void testDiedLeavingLawn() {
    Projectile pea = makePea(ProjectileType::Normal);
    auto observer = watch(pea);
    tests::FakeWorldContext context;
    for (int tick = 0; tick < 11; ++tick) {
        pea.update(context);
    }

    check(pea.isDead(), "the pea left the lawn");
    check(observer->count(EventType::Died) == 1, "one Died");
    check(observer->received.back().type == EventType::Died, "Died is the last event");
    check(observer->received[observer->received.size() - 2].type == EventType::Moved, "Moved just before Died");

    const auto eventsAtDeath = observer->received.size();
    pea.update(context);
    check(observer->received.size() == eventsAtDeath, "a gone pea sends nothing anymore");
}

// Hitting a zombie: the pea sends Died once (the zombie sends its own Damaged).
void testDiedOnHit() {
    Projectile pea = makePea(ProjectileType::Normal);
    auto observer = watch(pea);
    Zombie zombie = makeZombie();
    tests::FakeWorldContext context;
    context.zombie = &zombie;
    pea.update(context);

    check(pea.isDead(), "the pea hit the zombie");
    check(observer->count(EventType::Died) == 1, "one Died, not two");
    check(observer->received.back().type == EventType::Died, "Died is the last event");
    check(observer->count(EventType::Damaged) == 0, "Damaged belongs to the zombie, not to the pea");
}

// STATE CHANGED (TORCHWOOD) ==========================================================================

// The kind of pea is its state: lighting it sends StateChanged "Fire".
void testIgniteEvent() {
    Projectile pea = makePea(ProjectileType::Normal);
    auto observer = watch(pea);
    pea.ignite(2.0f);

    check(observer->count(EventType::StateChanged) == 1, "ignite sends StateChanged");
    check(observer->first(EventType::StateChanged).identifier == "Fire", "with the NEW kind: \"Fire\"");
}

void testThawEvent() {
    Projectile pea = makePea(ProjectileType::Frozen);
    auto observer = watch(pea);
    pea.thaw();

    check(observer->count(EventType::StateChanged) == 1, "thaw sends StateChanged");
    check(observer->first(EventType::StateChanged).identifier == "Normal", "with the NEW kind: \"Normal\"");
}

// Through a real Torchwood: one StateChanged for the whole time inside it, and the next Moved says "Fire".
void testThroughTorchwood() {
    Projectile pea = makePea(ProjectileType::Normal);
    auto observer = watch(pea);
    logic::Torchwood torchwood = makeTorchwood();
    tests::FakeWorldContext context;
    context.passedPlant = &torchwood;
    pea.update(context);
    pea.update(context);
    pea.update(context);

    check(observer->count(EventType::StateChanged) == 1, "three ticks in the Torchwood: one StateChanged");
    check(observer->received.back().identifier == "Fire", "afterwards it flies on as \"Fire\"");
}

} // namespace

int main() {
    testProjectileNames();
    testMovedEvent();
    testFrozenIdentifier();
    testDiedLeavingLawn();
    testDiedOnHit();
    testIgniteEvent();
    testThawEvent();
    testThroughTorchwood();
    return tests::result();
}
