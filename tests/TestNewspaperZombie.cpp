#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/model/Plant.h"
#include "logic/model/zombies/NewspaperZombie.h"
#include "tests/FakeWorldContext.h"
#include "tests/TestHelpers.h"

using logic::Cell;
using logic::DeathCause;
using logic::NewspaperZombie;
using logic::Plant;
using logic::Vec2;
using logic::ZombieStats;
using tests::almostEqual;
using tests::check;

namespace {

// Simple numbers: newspaper 150, health 270, 0.01 per tick (0.03 angry), a bite every 30 ticks (15 angry).
ZombieStats makeStats() {
    ZombieStats stats;
    stats.health = 270;
    stats.armour = 150;
    stats.speed = 0.01f;
    stats.angrySpeed = 0.03f;
    stats.biteDamage = 50;
    stats.biteInterval = 30;
    stats.angryBiteInterval = 15;
    stats.reward = 250;
    return stats;
}

NewspaperZombie makeZombie() {
    return NewspaperZombie(Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 1, makeStats());
}

// Plant is abstract, so the eating test needs a small subclass.
class TestPlant : public Plant {
public:
    explicit TestPlant(int health) : Plant(logic::PlantType::WallNut, Vec2{0.4f, 0.2f}, 0.2f, 0.3f, Cell{1, 6}, makePlantStats(health)) {}

    void update(logic::WorldContext& /*context*/) override {}

private:
    static logic::PlantStats makePlantStats(int health) {
        logic::PlantStats stats;
        stats.health = health;
        return stats;
    }
};

// With its newspaper it is a normal zombie.
void testStartsCalm() {
    tests::FakeWorldContext context;
    NewspaperZombie zombie = makeZombie();
    check(!zombie.isAngry(), "starts calm");
    check(zombie.getBiteInterval() == 30, "normal bite interval");
    check(zombie.getLane() == 1, "lane");

    for (int tick = 0; tick < 10; ++tick) {
        zombie.update(context);
    }
    check(almostEqual(zombie.getPosition().x, 0.5f - 10 * 0.01f), "walks at normal speed");
}

// Damage to the newspaper alone doesn't make it angry.
void testDamagedNewspaperStaysCalm() {
    NewspaperZombie zombie = makeZombie();
    zombie.takeDamage(100);
    check(!zombie.isAngry(), "calm with 50 newspaper left");
    zombie.takeDamage(49);
    check(!zombie.isAngry(), "calm with 1 newspaper left");
}

// Destroying the newspaper makes it angry: faster walking and biting.
void testBecomesAngry() {
    tests::FakeWorldContext context;
    NewspaperZombie zombie = makeZombie();
    zombie.takeDamage(150);
    check(zombie.isAngry(), "angry when the newspaper is destroyed");
    check(!zombie.isDead(), "still alive");
    check(zombie.getBiteInterval() == 15, "angry bite interval");

    for (int tick = 0; tick < 10; ++tick) {
        zombie.update(context);
    }
    check(almostEqual(zombie.getPosition().x, 0.5f - 10 * 0.03f), "walks at angry speed");
    check(zombie.getStateName() == "Walking", "still Walking (angry is not a state)");
}

// The rest of the damage goes on to health, and it still becomes angry.
void testOverflowDamage() {
    NewspaperZombie zombie = makeZombie();
    zombie.takeDamage(200); // 150 newspaper + 50 health
    check(zombie.isAngry(), "angry after overflow damage");
    zombie.takeDamage(219);
    check(!zombie.isDead(), "1 health left");
    zombie.takeDamage(1);
    check(zombie.isDead(), "dead after 270 health");
}

// Hitting it again doesn't change anything: it stays angry.
void testStaysAngry() {
    NewspaperZombie zombie = makeZombie();
    zombie.takeDamage(150);
    zombie.takeDamage(10);
    zombie.takeDamage(10);
    check(zombie.isAngry(), "stays angry");
    check(zombie.getBiteInterval() == 15, "angry bite interval stays");
}

// Killed by an explosion: the newspaper isn't "lost", so it doesn't become angry.
void testKilledIsNotAngry() {
    NewspaperZombie zombie = makeZombie();
    zombie.kill(DeathCause::Explosion);
    check(zombie.isDead(), "dead");
    check(!zombie.isAngry(), "not angry when killed by an explosion");
}

// Slowed and angry at the same time: angry speed times the slow factor.
void testSlowedAndAngry() {
    tests::FakeWorldContext context;
    NewspaperZombie zombie = makeZombie();
    zombie.applySlow(0.5f, 100);
    zombie.takeDamage(150);

    check(zombie.getBiteInterval() == 30, "angry bite interval divided by the slow (15 / 0.5)");
    for (int tick = 0; tick < 10; ++tick) {
        zombie.update(context);
    }
    check(almostEqual(zombie.getPosition().x, 0.5f - 10 * 0.03f * 0.5f), "angry speed times slow factor");
}

// Becoming angry while eating: the next bite already uses the angry interval.
void testAngryWhileEating() {
    tests::FakeWorldContext context;
    TestPlant plant(50); // one bite kills it
    context.plant = &plant;
    NewspaperZombie zombie = makeZombie();

    zombie.update(context); // starts eating
    for (int tick = 0; tick < 10; ++tick) {
        zombie.update(context);
    }
    check(zombie.getStateName() == "Eating", "eating");

    // 10 ticks chewed; angry interval 15, so the bite comes 5 ticks later instead of 20.
    zombie.takeDamage(150);
    for (int tick = 0; tick < 4; ++tick) {
        zombie.update(context);
    }
    check(!plant.isDead(), "no bite after 14 ticks");
    zombie.update(context);
    check(plant.isDead(), "bite after 15 ticks (angry interval)");
}

// The subclass passes its own type: no one has to tell it what it is.
void testType() {
    check(makeZombie().getType() == logic::ZombieType::Newspaper, "a Newspaper zombie knows its type");
}

} // namespace

int main() {
    testType();
    testStartsCalm();
    testDamagedNewspaperStaysCalm();
    testBecomesAngry();
    testOverflowDamage();
    testStaysAngry();
    testKilledIsNotAngry();
    testSlowedAndAngry();
    testAngryWhileEating();
    return tests::result();
}
