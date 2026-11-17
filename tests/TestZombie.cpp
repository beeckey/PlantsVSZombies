#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/model/Zombie.h"
#include "logic/world/WorldContext.h"
#include "tests/TestHelpers.h"

using logic::DeathCause;
using logic::Vec2;
using logic::Zombie;
using logic::ZombieStats;
using tests::almostEqual;
using tests::check;

namespace {

// Simple numbers, so the expected results are easy to calculate by hand.
ZombieStats makeStats(int health, int armour) {
    ZombieStats stats;
    stats.health = health;
    stats.armour = armour;
    stats.speed = 0.01f;
    stats.biteDamage = 50;
    stats.biteInterval = 30;
    stats.reward = 100;
    return stats;
}

// Counts how often onArmourLost is called, which can't be seen from outside a normal Zombie.
class CountingZombie : public Zombie {
public:
    CountingZombie(int health, int armour) : Zombie(Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(health, armour)) {}

    int armourLostCount = 0;

protected:
    void onArmourLost() override {
        ++armourLostCount;
    }
};

void testConstructor() {
    const Zombie zombie(Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 3, makeStats(100, 0));
    check(zombie.getLane() == 3, "lane");
    check(zombie.getBiteDamage() == 50, "bite damage");
    check(almostEqual(zombie.getPosition().x, 0.5f), "start x");
    check(!zombie.isDead(), "starts alive");
}

// Every update is one tick: x decreases by speed.
void testWalking() {
    logic::WorldContext context;
    Zombie zombie(Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 0, makeStats(100, 0));

    for (int tick = 0; tick < 10; ++tick) {
        zombie.update(context);
    }
    check(almostEqual(zombie.getPosition().x, 0.5f - 10 * 0.01f), "walks left 10 ticks");
    check(almostEqual(zombie.getPosition().y, 0.2f), "y doesn't change");
}

// Slowed for 4 ticks at half speed, then normal speed again.
void testSlowStops() {
    logic::WorldContext context;
    Zombie zombie(Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.applySlow(0.5f, 4);

    for (int tick = 0; tick < 4; ++tick) {
        zombie.update(context);
    }
    check(almostEqual(zombie.getPosition().x, 0.5f - 4 * 0.005f), "slowed for 4 ticks");

    for (int tick = 0; tick < 2; ++tick) {
        zombie.update(context);
    }
    check(almostEqual(zombie.getPosition().x, 0.5f - 4 * 0.005f - 2 * 0.01f), "normal speed after the slow");
}

// A second slow starts the duration again.
void testSlowRefresh() {
    logic::WorldContext context;
    Zombie zombie(Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.applySlow(0.5f, 2);
    zombie.update(context);
    zombie.applySlow(0.5f, 2);
    zombie.update(context);
    zombie.update(context);
    check(almostEqual(zombie.getPosition().x, 0.5f - 3 * 0.005f), "slow refreshed");
}

void testDamageWithoutArmour() {
    Zombie zombie(Vec2{}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.takeDamage(99);
    check(!zombie.isDead(), "alive with 1 health");
    zombie.takeDamage(1);
    check(zombie.isDead(), "dead at exactly 0 health");
}

void testOverkill() {
    Zombie zombie(Vec2{}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.takeDamage(150);
    check(zombie.isDead(), "dead below 0 health");
}

// Armour 50, health 100: 149 damage leaves 1 health, because the rest goes on to health.
void testArmourAbsorbsFirst() {
    CountingZombie zombie(100, 50);
    zombie.takeDamage(149);
    check(!zombie.isDead(), "rest of the damage goes to health (alive)");
    check(zombie.armourLostCount == 1, "armour lost once");
    zombie.takeDamage(1);
    check(zombie.isDead(), "rest of the damage goes to health (dead)");
}

// Damage smaller than the armour doesn't touch health.
void testArmourBlocks() {
    CountingZombie zombie(100, 50);
    zombie.takeDamage(30);
    check(zombie.armourLostCount == 0, "armour not lost yet");
    zombie.takeDamage(19);
    check(zombie.armourLostCount == 0, "armour has 1 left");
    // 1 armour + 99 health
    zombie.takeDamage(100);
    check(!zombie.isDead(), "health untouched by blocked damage");
    check(zombie.armourLostCount == 1, "armour lost");
}

// Damage exactly equal to the armour.
void testArmourExact() {
    CountingZombie zombie(100, 50);
    zombie.takeDamage(50);
    check(zombie.armourLostCount == 1, "armour lost with exact damage");
    check(!zombie.isDead(), "health untouched with exact damage");
    zombie.takeDamage(100);
    check(zombie.isDead(), "dead after the armour is gone");
}

// onArmourLost is called only once, even when hit again without armour.
void testArmourLostOnce() {
    CountingZombie zombie(1000, 50);
    zombie.takeDamage(60);
    zombie.takeDamage(10);
    zombie.takeDamage(10);
    check(zombie.armourLostCount == 1, "armour lost only once");
}

void testNoArmourNeverLost() {
    CountingZombie zombie(100, 0);
    zombie.takeDamage(10);
    check(zombie.armourLostCount == 0, "no armour, never lost");
}

// Explosions and lawn mowers kill regardless of health and armour.
void testKill() {
    Zombie zombie(Vec2{}, 0.1f, 0.3f, 0, makeStats(1000, 1000));
    zombie.kill(DeathCause::Explosion);
    check(zombie.isDead(), "killed despite health and armour");
}

// STATES ===========================================================================================

// A new zombie always starts walking.
void testStartsWalking() {
    const Zombie zombie(Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 0, makeStats(100, 0));
    check(zombie.getStateName() == "Walking", "starts in Walking");
}

// A walking zombie stays walking while nothing happens.
void testStaysWalking() {
    logic::WorldContext context;
    Zombie zombie(Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 0, makeStats(100, 0));
    for (int tick = 0; tick < 5; ++tick) {
        zombie.update(context);
    }
    check(zombie.getStateName() == "Walking", "still Walking after updates");
}

// kill switches to Dying.
void testKillGoesToDying() {
    Zombie zombie(Vec2{}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.kill(DeathCause::LawnMower);
    check(zombie.getStateName() == "Dying", "Dying after kill");
}

// Dying from damage also switches to Dying, not only kill.
void testDamageGoesToDying() {
    Zombie zombie(Vec2{}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.takeDamage(100);
    check(zombie.getStateName() == "Dying", "Dying after lethal damage");
}

// Damage that isn't lethal keeps the zombie walking.
void testDamageKeepsWalking() {
    Zombie zombie(Vec2{}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.takeDamage(99);
    check(zombie.getStateName() == "Walking", "still Walking with 1 health");
}

// A dying zombie doesn't move and never leaves Dying.
void testDyingDoesNotMove() {
    logic::WorldContext context;
    Zombie zombie(Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.kill(DeathCause::Explosion);
    for (int tick = 0; tick < 10; ++tick) {
        zombie.update(context);
    }
    check(almostEqual(zombie.getPosition().x, 0.5f), "dying zombie doesn't move");
    check(zombie.getStateName() == "Dying", "stays Dying after updates");
}

} // namespace

int main() {
    testConstructor();
    testWalking();
    testSlowStops();
    testSlowRefresh();
    testDamageWithoutArmour();
    testOverkill();
    testArmourAbsorbsFirst();
    testArmourBlocks();
    testArmourExact();
    testArmourLostOnce();
    testNoArmourNeverLost();
    testKill();
    testStartsWalking();
    testStaysWalking();
    testKillGoesToDying();
    testDamageGoesToDying();
    testDamageKeepsWalking();
    testDyingDoesNotMove();
    return tests::result();
}
