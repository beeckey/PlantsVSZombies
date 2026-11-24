#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/model/Projectile.h"
#include "logic/model/Zombie.h"
#include "logic/model/plants/Torchwood.h"
#include "tests/FakeWorldContext.h"
#include "tests/TestHelpers.h"

using logic::Cell;
using logic::PlantStats;
using logic::Projectile;
using logic::ProjectileStats;
using logic::ProjectileType;
using logic::Shot;
using logic::Torchwood;
using logic::Vec2;
using logic::Zombie;
using logic::ZombieStats;
using tests::almostEqual;
using tests::check;

namespace {

// A Torchwood in lane 2, doubling the damage (like config/stats.json).
Torchwood makeTorchwood(int column, float multiplier = 2.0f) {
    PlantStats stats;
    stats.cost = 175;
    stats.health = 300;
    stats.damageMultiplier = multiplier;
    return Torchwood(Vec2{0.0f, 0.2f}, 0.2f, 0.3f, Cell{2, column}, stats);
}

// A pea in lane 2, 20 damage, flying 0.01 per tick.
Shot makeShot(ProjectileType type) {
    Shot shot;
    shot.position = Vec2{0.0f, 0.2f};
    shot.lane = 2;
    shot.damage = 20;
    shot.type = type;
    if (type == ProjectileType::Frozen) {
        shot.slowFactor = 0.5f;
        shot.slowDuration = 30;
    }
    return shot;
}

Projectile makePea(ProjectileType type) {
    ProjectileStats stats;
    stats.speed = 0.01f;
    const Shot shot = makeShot(type);
    return Projectile(shot.position, 0.05f, 0.05f, shot, stats);
}

// TORCHWOOD ON ITS OWN (onPeaPass called directly) ================================================

void testDoesNothingByItself() {
    tests::FakeWorldContext context;
    Torchwood torchwood = makeTorchwood(3);
    for (int tick = 0; tick < 100; ++tick) {
        torchwood.update(context);
    }
    check(!torchwood.isDead(), "still alive after 100 updates");
    check(context.shotCount == 0 && context.explosionCount == 0 && context.sunCount == 0, "does nothing by itself");
}

// A normal pea becomes a fire pea with double damage.
void testIgnitesNormalPea() {
    Torchwood torchwood = makeTorchwood(3);
    Projectile pea = makePea(ProjectileType::Normal);
    torchwood.onPeaPass(pea);
    check(pea.getType() == ProjectileType::Fire, "normal pea becomes fire");
    check(pea.getDamage() == 40, "fire pea: 20 * 2 = 40 damage");
}

// The chosen rule: a fire pea stays a fire pea, its damage isn't multiplied again.
void testFirePeaStaysFire() {
    Torchwood torchwood = makeTorchwood(3);
    Projectile pea = makePea(ProjectileType::Normal);
    torchwood.onPeaPass(pea);
    torchwood.onPeaPass(pea);
    check(pea.getType() == ProjectileType::Fire, "still fire");
    check(pea.getDamage() == 40, "multiplied only once");
}

// The chosen rule: a frozen pea thaws into a normal pea (same damage, no slow, not fire).
void testThawsFrozenPea() {
    Torchwood torchwood = makeTorchwood(3);
    Projectile pea = makePea(ProjectileType::Frozen);
    torchwood.onPeaPass(pea);
    check(pea.getType() == ProjectileType::Normal, "frozen pea becomes normal");
    check(pea.getDamage() == 20, "thawing doesn't change the damage");
}

// The multiplier comes from the stats, and the damage is rounded (not cut off).
void testMultiplierRounded() {
    Torchwood torchwood = makeTorchwood(3, 1.99f);
    Projectile pea = makePea(ProjectileType::Normal);
    torchwood.onPeaPass(pea);
    check(pea.getDamage() == 40, "20 * 1.99 = 39.8 rounds to 40");
}

// A thawed pea doesn't slow any more when it hits.
void testThawedPeaDoesNotSlow() {
    tests::FakeWorldContext context;
    ZombieStats zombieStats;
    zombieStats.health = 100;
    zombieStats.speed = 0.01f;
    zombieStats.biteInterval = 30;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, zombieStats);
    context.zombie = &zombie;

    Torchwood torchwood = makeTorchwood(3);
    Projectile pea = makePea(ProjectileType::Frozen);
    torchwood.onPeaPass(pea);
    pea.update(context); // hits
    check(zombie.getBiteInterval() == 30, "a thawed pea doesn't slow");
}

// THROUGH PROJECTILE::UPDATE (each plant acts once) ===============================================

// The pea overlaps the same Torchwood for many ticks: it only acts once.
void testSameTorchwoodOnce() {
    tests::FakeWorldContext context;
    Torchwood torchwood = makeTorchwood(3);
    context.passedPlant = &torchwood;

    Projectile normal = makePea(ProjectileType::Normal);
    for (int tick = 0; tick < 10; ++tick) {
        normal.update(context);
    }
    check(normal.getDamage() == 40, "10 ticks in one Torchwood: multiplied once");

    // The important case: one Torchwood must not thaw AND ignite a frozen pea.
    Projectile frozen = makePea(ProjectileType::Frozen);
    for (int tick = 0; tick < 10; ++tick) {
        frozen.update(context);
    }
    check(frozen.getType() == ProjectileType::Normal, "10 ticks in one Torchwood: frozen only thaws");
    check(frozen.getDamage() == 20, "and isn't ignited");
}

// Two Torchwoods after each other (different columns).
void testTwoTorchwoods() {
    tests::FakeWorldContext context;
    Torchwood first = makeTorchwood(3);
    Torchwood second = makeTorchwood(4);

    // Normal pea: fire after the first, still 40 after the second (chosen rule).
    Projectile normal = makePea(ProjectileType::Normal);
    context.passedPlant = &first;
    normal.update(context);
    normal.update(context);
    context.passedPlant = &second;
    normal.update(context);
    normal.update(context);
    check(normal.getType() == ProjectileType::Fire, "normal pea: fire after two Torchwoods");
    check(normal.getDamage() == 40, "normal pea: multiplied once, not twice");

    // Frozen pea: normal after the first, fire after the second (chosen rule).
    Projectile frozen = makePea(ProjectileType::Frozen);
    context.passedPlant = &first;
    frozen.update(context);
    check(frozen.getType() == ProjectileType::Normal, "frozen pea: normal after the first Torchwood");
    context.passedPlant = &second;
    frozen.update(context);
    check(frozen.getType() == ProjectileType::Fire, "frozen pea: fire after the second Torchwood");
    check(frozen.getDamage() == 40, "frozen pea: 40 damage after the second Torchwood");
}

// A dead Torchwood doesn't change anything (the fake, like the World, only gives living plants).
void testDeadTorchwood() {
    tests::FakeWorldContext context;
    Torchwood torchwood = makeTorchwood(3);
    torchwood.takeDamage(300);
    context.passedPlant = &torchwood;
    Projectile pea = makePea(ProjectileType::Normal);
    pea.update(context);
    check(pea.getType() == ProjectileType::Normal, "a dead Torchwood doesn't ignite");
}

// The pea is ignited before it hits a zombie in the same tick.
void testIgniteBeforeHit() {
    tests::FakeWorldContext context;
    ZombieStats zombieStats;
    zombieStats.health = 30; // a normal pea (20) wouldn't kill it, a fire pea (40) does
    zombieStats.speed = 0.01f;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, zombieStats);
    Torchwood torchwood = makeTorchwood(3);
    context.passedPlant = &torchwood;
    context.zombie = &zombie;

    Projectile pea = makePea(ProjectileType::Normal);
    pea.update(context);
    check(zombie.isDead(), "ignited first, then hit for 40");
}

// The subclass passes its own type: no one has to tell it what it is.
void testType() {
    check(makeTorchwood(3).getType() == logic::PlantType::Torchwood, "a Torchwood knows its type");
}

} // namespace

int main() {
    testType();
    testDoesNothingByItself();
    testIgnitesNormalPea();
    testFirePeaStaysFire();
    testThawsFrozenPea();
    testMultiplierRounded();
    testThawedPeaDoesNotSlow();
    testSameTorchwoodOnce();
    testTwoTorchwoods();
    testDeadTorchwood();
    testIgniteBeforeHit();
    return tests::result();
}
