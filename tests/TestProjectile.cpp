#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/model/Projectile.h"
#include "logic/model/Zombie.h"
#include "tests/FakeWorldContext.h"
#include "tests/TestHelpers.h"

using logic::Projectile;
using logic::ProjectileStats;
using logic::ProjectileType;
using logic::Shot;
using logic::Vec2;
using logic::Zombie;
using logic::ZombieStats;
using tests::almostEqual;
using tests::check;

namespace {

// Simple numbers: the pea flies 0.1 per tick.
ProjectileStats makeStats() {
    ProjectileStats stats;
    stats.speed = 0.1f;
    return stats;
}

// A normal pea in lane 2 at x 0.0, 20 damage.
Shot makeNormalShot() {
    Shot shot;
    shot.position = Vec2{0.0f, 0.2f};
    shot.lane = 2;
    shot.damage = 20;
    shot.type = ProjectileType::Normal;
    return shot;
}

// A frozen pea: halves the speed for 30 ticks.
Shot makeFrozenShot() {
    Shot shot = makeNormalShot();
    shot.type = ProjectileType::Frozen;
    shot.slowFactor = 0.5f;
    shot.slowDuration = 30;
    return shot;
}

// Like the factory will do: the position comes from the shot.
Projectile makeProjectile(const Shot& shot) {
    return Projectile(shot.position, 0.05f, 0.05f, shot, makeStats());
}

// A zombie that walks 0.01 per tick, 100 health, no armour.
ZombieStats makeZombieStats() {
    ZombieStats stats;
    stats.health = 100;
    stats.speed = 0.01f;
    stats.biteDamage = 50;
    stats.biteInterval = 30;
    return stats;
}

Zombie makeZombie() {
    return Zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeZombieStats());
}

// The Shot's data ends up in the projectile.
void testConstructor() {
    const Projectile pea = makeProjectile(makeNormalShot());
    check(pea.getLane() == 2, "lane from the shot");
    check(pea.getDamage() == 20, "damage from the shot");
    check(pea.getType() == ProjectileType::Normal, "type from the shot");
    check(almostEqual(pea.getPosition().x, 0.0f) && almostEqual(pea.getPosition().y, 0.2f), "position from the shot");
    check(!pea.isDead(), "starts alive");

    const Projectile frozen = makeProjectile(makeFrozenShot());
    check(frozen.getType() == ProjectileType::Frozen, "frozen type from the shot");
}

// Every update it moves speed to the right; y doesn't change.
void testMovesRight() {
    tests::FakeWorldContext context;
    Projectile pea = makeProjectile(makeNormalShot());
    for (int tick = 0; tick < 5; ++tick) {
        pea.update(context);
    }
    check(almostEqual(pea.getPosition().x, 0.5f), "moved 5 * 0.1 to the right");
    check(almostEqual(pea.getPosition().y, 0.2f), "y doesn't change");
    check(!pea.isDead(), "still flying");
}

// Gone once it has completely left the lawn on the right (left edge past x = 1).
void testLeavesTheLawn() {
    tests::FakeWorldContext context;
    Projectile pea = makeProjectile(makeNormalShot()); // x 0.0, width 0.05
    for (int tick = 0; tick < 10; ++tick) {
        pea.update(context);
    }
    check(!pea.isDead(), "x 1.0: left edge 0.975, still on the lawn");
    pea.update(context);
    check(pea.isDead(), "x 1.1: left edge 1.075, gone");
}

// A normal pea: damage, no slow, and the pea is gone.
void testNormalHit() {
    tests::FakeWorldContext context;
    Zombie zombie = makeZombie();
    context.zombie = &zombie;
    Projectile pea = makeProjectile(makeNormalShot());

    pea.update(context);
    check(pea.isDead(), "a normal pea is gone after a hit");

    // 4 more peas of 20 = 100 damage in total: the zombie dies.
    for (int peaNumber = 0; peaNumber < 4; ++peaNumber) {
        Projectile next = makeProjectile(makeNormalShot());
        next.update(context);
    }
    check(zombie.isDead(), "5 normal peas of 20 kill a zombie with 100 health");

    // A normal pea doesn't slow: test on a fresh zombie.
    Zombie other = makeZombie();
    context.zombie = &other;
    Projectile another = makeProjectile(makeNormalShot());
    another.update(context);
    tests::FakeWorldContext empty;
    other.update(empty);
    check(almostEqual(other.getPosition().x, 0.5f - 0.01f), "a normal pea doesn't slow");
}

// A gone pea hits only once, even if it is updated again.
void testHitsOnlyOnce() {
    tests::FakeWorldContext context;
    Zombie zombie = makeZombie();
    context.zombie = &zombie;
    Projectile pea = makeProjectile(makeNormalShot());
    for (int tick = 0; tick < 10; ++tick) {
        pea.update(context);
    }
    // 10 hits of 20 would kill it; one hit leaves 80.
    check(!zombie.isDead(), "one pea hits only once");
}

// A frozen pea: damage, the slow, and the pea is gone.
void testFrozenHit() {
    tests::FakeWorldContext context;
    Zombie zombie = makeZombie();
    context.zombie = &zombie;
    Projectile pea = makeProjectile(makeFrozenShot());

    pea.update(context);
    check(pea.isDead(), "a frozen pea is gone after a hit");

    tests::FakeWorldContext empty;
    zombie.update(empty);
    check(almostEqual(zombie.getPosition().x, 0.5f - 0.01f * 0.5f), "the zombie walks at half speed");
    check(zombie.getBiteInterval() == 60, "and bites half as fast (30 / 0.5)");
}

// A dead zombie isn't hit: the pea flies on (the fake, like the World, only gives living zombies).
void testDeadZombieNotHit() {
    tests::FakeWorldContext context;
    Zombie zombie = makeZombie();
    zombie.kill(logic::DeathCause::Plant);
    context.zombie = &zombie;
    Projectile pea = makeProjectile(makeNormalShot());
    pea.update(context);
    check(!pea.isDead(), "flies on past a dead zombie");
    check(almostEqual(pea.getPosition().x, 0.1f), "and keeps moving");
}

// A gone pea doesn't move any more.
void testDeadDoesNotMove() {
    tests::FakeWorldContext context;
    Zombie zombie = makeZombie();
    context.zombie = &zombie;
    Projectile pea = makeProjectile(makeNormalShot());
    pea.update(context);
    const float x = pea.getPosition().x;
    context.zombie = nullptr;
    pea.update(context);
    check(almostEqual(pea.getPosition().x, x), "a gone pea doesn't move");
}

} // namespace

int main() {
    testConstructor();
    testMovesRight();
    testLeavesTheLawn();
    testNormalHit();
    testHitsOnlyOnce();
    testFrozenHit();
    testDeadZombieNotHit();
    testDeadDoesNotMove();
    return tests::result();
}
