#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/model/Plant.h"
#include "logic/model/Zombie.h"
#include "logic/model/plants/PotatoMine.h"
#include "tests/FakeWorldContext.h"
#include "tests/TestHelpers.h"

using logic::Cell;
using logic::DeathCause;
using logic::Plant;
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

// Plant is abstract, so the eating tests need a small subclass.
class TestPlant : public Plant {
public:
    explicit TestPlant(int health) : Plant(logic::PlantType::WallNut, Vec2{0.4f, 0.2f}, 0.2f, 0.3f, Cell{2, 6}, makePlantStats(health)) {}

    void update(logic::WorldContext& /*context*/) override {}

private:
    static logic::PlantStats makePlantStats(int health) {
        logic::PlantStats stats;
        stats.health = health;
        return stats;
    }
};

// Counts how often onArmourLost is called, which can't be seen from outside a normal Zombie.
class CountingZombie : public Zombie {
public:
    CountingZombie(int health, int armour) : Zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(health, armour)) {}

    int armourLostCount = 0;

protected:
    void onArmourLost() override {
        ++armourLostCount;
    }
};

void testConstructor() {
    const Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 3, makeStats(100, 0));
    check(zombie.getLane() == 3, "lane");
    check(zombie.getBiteDamage() == 50, "bite damage");
    check(almostEqual(zombie.getPosition().x, 0.5f), "start x");
    check(!zombie.isDead(), "starts alive");
}

// Every update is one tick: x decreases by speed.
void testWalking() {
    tests::FakeWorldContext context;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 0, makeStats(100, 0));

    for (int tick = 0; tick < 10; ++tick) {
        zombie.update(context);
    }
    check(almostEqual(zombie.getPosition().x, 0.5f - 10 * 0.01f), "walks left 10 ticks");
    check(almostEqual(zombie.getPosition().y, 0.2f), "y doesn't change");
}

// Slowed for 4 ticks at half speed, then normal speed again.
void testSlowStops() {
    tests::FakeWorldContext context;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 0, makeStats(100, 0));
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

// move(distance) moves exactly that far: speed and slow don't matter (used for the vault).
void testMoveDistanceIgnoresSlow() {
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.move(0.1f);
    check(almostEqual(zombie.getPosition().x, 0.4f), "move(distance) moves that distance");

    zombie.applySlow(0.5f, 100);
    zombie.move(0.1f);
    check(almostEqual(zombie.getPosition().x, 0.3f), "move(distance) ignores the slow");
    check(almostEqual(zombie.getPosition().y, 0.2f), "move(distance) doesn't change y");
}

// A second slow starts the duration again.
void testSlowRefresh() {
    tests::FakeWorldContext context;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.applySlow(0.5f, 2);
    zombie.update(context);
    zombie.applySlow(0.5f, 2);
    zombie.update(context);
    zombie.update(context);
    check(almostEqual(zombie.getPosition().x, 0.5f - 3 * 0.005f), "slow refreshed");
}

void testDamageWithoutArmour() {
    Zombie zombie(logic::ZombieType::Basic, Vec2{}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.takeDamage(99);
    check(!zombie.isDead(), "alive with 1 health");
    zombie.takeDamage(1);
    check(zombie.isDead(), "dead at exactly 0 health");
}

void testOverkill() {
    Zombie zombie(logic::ZombieType::Basic, Vec2{}, 0.1f, 0.3f, 0, makeStats(100, 0));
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
    Zombie zombie(logic::ZombieType::Basic, Vec2{}, 0.1f, 0.3f, 0, makeStats(1000, 1000));
    zombie.kill(DeathCause::Explosion);
    check(zombie.isDead(), "killed despite health and armour");
}

// STATES ===========================================================================================

// A new zombie always starts walking.
void testStartsWalking() {
    const Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 0, makeStats(100, 0));
    check(zombie.getStateName() == "Walking", "starts in Walking");
}

// A walking zombie stays walking while nothing happens.
void testStaysWalking() {
    tests::FakeWorldContext context;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 0, makeStats(100, 0));
    for (int tick = 0; tick < 5; ++tick) {
        zombie.update(context);
    }
    check(zombie.getStateName() == "Walking", "still Walking after updates");
}

// kill switches to Dying.
// kill() only marks the zombie dead; the switch to Dying happens in the next update.
void testKillGoesToDying() {
    tests::FakeWorldContext context;
    Zombie zombie(logic::ZombieType::Basic, Vec2{}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.kill(DeathCause::LawnMower);
    zombie.update(context);
    check(zombie.getStateName() == "Dying", "Dying after kill");
}

// Dying from damage also switches to Dying, not only kill.
void testDamageGoesToDying() {
    tests::FakeWorldContext context;
    Zombie zombie(logic::ZombieType::Basic, Vec2{}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.takeDamage(100);
    zombie.update(context);
    check(zombie.getStateName() == "Dying", "Dying after lethal damage");
}

// Damage that isn't lethal keeps the zombie walking.
void testDamageKeepsWalking() {
    Zombie zombie(logic::ZombieType::Basic, Vec2{}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.takeDamage(99);
    check(zombie.getStateName() == "Walking", "still Walking with 1 health");
}

// A dying zombie doesn't move and never leaves Dying.
void testDyingDoesNotMove() {
    tests::FakeWorldContext context;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.kill(DeathCause::Explosion);
    for (int tick = 0; tick < 10; ++tick) {
        zombie.update(context);
    }
    check(almostEqual(zombie.getPosition().x, 0.5f), "dying zombie doesn't move");
    check(zombie.getStateName() == "Dying", "stays Dying after updates");
}

// The update right after kill() must not walk one more step first.
void testNoStepAfterKill() {
    tests::FakeWorldContext context;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 0, makeStats(100, 0));
    zombie.kill(DeathCause::Plant);
    zombie.update(context);
    check(almostEqual(zombie.getPosition().x, 0.5f), "no step in the update after kill");
}

// EATING ===========================================================================================
// makeStats: bite damage 50, bite interval 30 ticks.
// The tick in which the zombie touches the plant only switches to Eating; the bites start after that.

// Touching a plant: switch to Eating, without moving in that tick.
void testTouchingPlantStartsEating() {
    tests::FakeWorldContext context;
    TestPlant plant(300);
    context.plant = &plant;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));

    zombie.update(context);
    check(zombie.getStateName() == "Eating", "Eating after touching a plant");
    check(almostEqual(zombie.getPosition().x, 0.5f), "doesn't move in the tick it reaches the plant");

    for (int tick = 0; tick < 10; ++tick) {
        zombie.update(context);
    }
    check(almostEqual(zombie.getPosition().x, 0.5f), "doesn't move while eating");
}

// Choice (b): the first bite comes after one bite interval, not right away.
void testFirstBiteAfterInterval() {
    tests::FakeWorldContext context;
    TestPlant plant(50); // one bite kills it
    context.plant = &plant;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));

    zombie.update(context); // starts eating
    for (int tick = 0; tick < 29; ++tick) {
        zombie.update(context);
    }
    check(!plant.isDead(), "no bite after 29 eating ticks");
    zombie.update(context);
    check(plant.isDead(), "first bite after 30 eating ticks");
}

// 300 health and 50 per bite: 6 bites, one every 30 ticks.
void testBitesEveryInterval() {
    tests::FakeWorldContext context;
    TestPlant plant(300);
    context.plant = &plant;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));

    zombie.update(context); // starts eating
    for (int tick = 0; tick < 5 * 30 + 29; ++tick) {
        zombie.update(context);
    }
    check(!plant.isDead(), "alive after 5 bites");
    zombie.update(context);
    check(plant.isDead(), "dead after the 6th bite");
}

// When the plant is eaten, the zombie walks on.
void testWalksOnAfterEating() {
    tests::FakeWorldContext context;
    TestPlant plant(50);
    context.plant = &plant;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));

    for (int tick = 0; tick < 31; ++tick) {
        zombie.update(context);
    }
    check(plant.isDead(), "plant eaten");
    zombie.update(context);
    check(zombie.getStateName() == "Walking", "Walking again after the plant died");

    zombie.update(context);
    check(zombie.getPosition().x < 0.5f, "moves again after eating");
}

// The plant disappears while the zombie eats it (shovel, explosion): walk on.
void testPlantRemovedWhileEating() {
    tests::FakeWorldContext context;
    TestPlant plant(300);
    context.plant = &plant;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));

    for (int tick = 0; tick < 10; ++tick) {
        zombie.update(context);
    }
    context.plant = nullptr;
    zombie.update(context);
    check(zombie.getStateName() == "Walking", "Walking when the plant is gone");
    check(!plant.isDead(), "the removed plant was not killed");
}

// A dying zombie stops biting.
void testDyingWhileEating() {
    tests::FakeWorldContext context;
    TestPlant plant(50);
    context.plant = &plant;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));

    for (int tick = 0; tick < 10; ++tick) {
        zombie.update(context);
    }
    zombie.kill(DeathCause::Explosion);
    for (int tick = 0; tick < 100; ++tick) {
        zombie.update(context);
    }
    check(zombie.getStateName() == "Dying", "Dying, not Eating");
    check(!plant.isDead(), "a dying zombie doesn't bite");
}

// Killed while eating, and the plant dies in the same tick (like a Potato Mine exploding):
// Eating would switch to Walking, but a dead zombie must end up in Dying.
void testKilledWhileEatingWhenPlantDies() {
    tests::FakeWorldContext context;
    TestPlant plant(50);
    context.plant = &plant;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));

    zombie.update(context); // starts eating
    check(zombie.getStateName() == "Eating", "eating");
    zombie.kill(DeathCause::Explosion);
    plant.takeDamage(50);
    zombie.update(context);
    check(zombie.getStateName() == "Dying", "Dying, not Walking");
    zombie.update(context);
    check(zombie.getStateName() == "Dying", "stays Dying");
}

// SLOW AND BITE INTERVAL ===========================================================================

// The bite interval is divided by the slow factor while slowed.
void testSlowedBiteInterval() {
    tests::FakeWorldContext context;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));
    check(zombie.getBiteInterval() == 30, "bite interval 30 without slow");

    zombie.applySlow(0.5f, 5);
    check(zombie.getBiteInterval() == 60, "bite interval 60 while slowed by 0.5");

    for (int tick = 0; tick < 5; ++tick) {
        zombie.update(context);
    }
    check(zombie.getBiteInterval() == 30, "bite interval 30 again after the slow");
}

// A slowed zombie bites every 60 ticks instead of 30.
void testSlowedZombieBitesSlower() {
    tests::FakeWorldContext context;
    TestPlant plant(50);
    context.plant = &plant;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));
    zombie.applySlow(0.5f, 1000);

    zombie.update(context); // starts eating
    for (int tick = 0; tick < 59; ++tick) {
        zombie.update(context);
    }
    check(!plant.isDead(), "slowed: no bite after 59 ticks");
    zombie.update(context);
    check(plant.isDead(), "slowed: first bite after 60 ticks");
}

// The slow is an effect: it also wears off while the zombie is eating (not only while walking).
void testSlowWearsOffWhileEating() {
    tests::FakeWorldContext context;
    TestPlant plant(100000);
    context.plant = &plant;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));
    zombie.applySlow(0.5f, 20);

    for (int tick = 0; tick < 20; ++tick) {
        zombie.update(context);
    }
    check(zombie.getStateName() == "Eating", "still eating");
    check(zombie.getBiteInterval() == 30, "slow wore off while eating");

    // Walking after the plant is gone: normal speed again.
    context.plant = nullptr;
    zombie.update(context); // back to Walking
    zombie.update(context);
    check(almostEqual(zombie.getPosition().x, 0.5f - 0.01f), "normal speed after eating");
}

// CONTACT (onZombieContact) ========================================================================

// Counts how often a zombie touches it, which a normal plant doesn't show.
class ContactCountingPlant : public Plant {
public:
    explicit ContactCountingPlant(int health) : Plant(logic::PlantType::WallNut, Vec2{0.4f, 0.2f}, 0.2f, 0.3f, Cell{2, 6}, makePlantStats(health)) {}

    void update(logic::WorldContext& /*context*/) override {}
    void onZombieContact(logic::WorldContext& /*context*/) override { ++contacts; }

    int contacts = 0;

private:
    static logic::PlantStats makePlantStats(int health) {
        logic::PlantStats stats;
        stats.health = health;
        return stats;
    }
};

// Like the real World: an explosion kills the zombie it was given.
class KillingContext : public tests::FakeWorldContext {
public:
    Zombie* victim = nullptr;

    void explode(logic::Cell center, int radius) override {
        FakeWorldContext::explode(center, radius);
        if (victim != nullptr) {
            victim->kill(DeathCause::Explosion);
        }
    }
};

// A Potato Mine in cell {2, 6}, armed after armTime ticks.
logic::PotatoMine makeMine(int armTime) {
    logic::PlantStats stats;
    stats.health = 300;
    stats.armTime = armTime;
    return logic::PotatoMine(Vec2{0.4f, 0.2f}, 0.2f, 0.3f, Cell{2, 6}, stats);
}

// The plant is touched exactly once: on the first tick of eating, not on every bite.
void testContactOnce() {
    tests::FakeWorldContext context;
    ContactCountingPlant plant(1000);
    context.plant = &plant;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));

    zombie.update(context); // Walking -> Eating, no contact yet
    check(plant.contacts == 0, "no contact while switching to Eating");
    zombie.update(context); // first tick of Eating
    check(plant.contacts == 1, "contact on the first tick of eating");
    for (int tick = 0; tick < 100; ++tick) {
        zombie.update(context);
    }
    check(plant.contacts == 1, "still one contact after several bites");
}

// Eating a new plant (a new EatingState) touches that plant again.
void testContactAgainAfterWalking() {
    tests::FakeWorldContext context;
    ContactCountingPlant first(50);  // one bite kills it
    ContactCountingPlant second(50);
    context.plant = &first;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));

    for (int tick = 0; tick < 32; ++tick) {
        zombie.update(context);
    }
    check(first.isDead(), "first plant eaten");
    context.plant = &second;
    zombie.update(context);
    zombie.update(context);
    zombie.update(context);
    check(second.contacts == 1, "the second plant is touched too");
}

// An unarmed mine is just eaten: no explosion.
void testEatsUnarmedMine() {
    tests::FakeWorldContext context;
    logic::PotatoMine mine = makeMine(1000);
    context.plant = &mine;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));

    for (int tick = 0; tick < 200; ++tick) {
        zombie.update(context);
    }
    check(context.explosionCount == 0, "unarmed mine doesn't explode");
    check(mine.isDead(), "unarmed mine is eaten (6 bites)");
}

// An armed mine explodes on contact, and the zombie stops eating at once.
void testArmedMineExplodes() {
    tests::FakeWorldContext context;
    logic::PotatoMine mine = makeMine(0);
    context.plant = &mine;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));

    zombie.update(context); // Walking -> Eating
    zombie.update(context); // contact: boom
    check(context.explosionCount == 1, "armed mine explodes on contact");
    check(context.lastExplosionCenter == (Cell{2, 6}), "explosion in the mine's cell");
    check(mine.isDead(), "mine is gone");
    // The fake doesn't kill anyone, so this zombie survives and walks on.
    check(zombie.getStateName() == "Walking", "Walking again after the mine is gone");
}

// Like in the real game: the explosion kills the zombie during its own update -> Dying, not Walking.
void testKilledByMineIsDying() {
    KillingContext context;
    logic::PotatoMine mine = makeMine(0);
    context.plant = &mine;
    Zombie zombie(logic::ZombieType::Basic, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(100, 0));
    context.victim = &zombie;

    zombie.update(context); // Walking -> Eating
    zombie.update(context); // contact: boom, the zombie dies in its own update
    check(zombie.isDead(), "killed by the mine");
    check(zombie.getStateName() == "Dying", "Dying right after the explosion");

    const float x = zombie.getPosition().x;
    zombie.update(context);
    check(zombie.getStateName() == "Dying", "stays Dying");
    check(almostEqual(zombie.getPosition().x, x), "doesn't walk on");
}

// A Zombie keeps the type it was made with (the identifier for its events).
void testType() {
    const Zombie basic(logic::ZombieType::Basic, Vec2{}, 0.1f, 0.3f, 0, makeStats(100, 0));
    const Zombie cone(logic::ZombieType::Conehead, Vec2{}, 0.1f, 0.3f, 0, makeStats(100, 50));
    check(basic.getType() == logic::ZombieType::Basic, "a Basic zombie knows its type");
    check(cone.getType() == logic::ZombieType::Conehead, "a Conehead (plain Zombie class) knows its type");
}

} // namespace

int main() {
    testType();
    testConstructor();
    testWalking();
    testSlowStops();
    testMoveDistanceIgnoresSlow();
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
    testNoStepAfterKill();
    testTouchingPlantStartsEating();
    testFirstBiteAfterInterval();
    testBitesEveryInterval();
    testWalksOnAfterEating();
    testPlantRemovedWhileEating();
    testDyingWhileEating();
    testKilledWhileEatingWhenPlantDies();
    testSlowedBiteInterval();
    testSlowedZombieBitesSlower();
    testSlowWearsOffWhileEating();
    testContactOnce();
    testContactAgainAfterWalking();
    testEatsUnarmedMine();
    testArmedMineExplodes();
    testKilledByMineIsDying();
    return tests::result();
}
