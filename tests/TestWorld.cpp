#include "headless/HeadlessFactory.h"
#include "logic/config/ConfigLoader.h"
#include "logic/config/LevelConfig.h"
#include "logic/core/Event.h"
#include "logic/model/LawnMower.h"
#include "logic/model/Projectile.h"
#include "logic/model/Sun.h"
#include "logic/model/Zombie.h"
#include "logic/util/Random.h"
#include "logic/world/Lawn.h"
#include "logic/world/World.h"
#include "tests/RecordingObserver.h"
#include "tests/TestHelpers.h"

#include <exception>
#include <optional>
#include <memory>
#include <string>
#include <vector>

using logic::EventType;
using logic::LevelConfig;
using logic::Lawn;
using logic::World;
using tests::check;
using tests::RecordingObserver;

namespace {

// A factory for the tests: makes the same models as the HeadlessFactory, but remembers what it made,
// so a test can reach entities the World owns (the World doesn't hand them out).
class SpyFactory final : public logic::AbstractFactory {
public:
    explicit SpyFactory(std::shared_ptr<const logic::Stats> stats) : real{std::move(stats)} {}

    std::unique_ptr<logic::Plant> createPlant(logic::PlantType type, logic::Cell cell) override {
        return real.createPlant(type, cell);
    }
    std::unique_ptr<logic::Zombie> createZombie(logic::ZombieType type, int lane) override {
        std::unique_ptr<logic::Zombie> zombie = real.createZombie(type, lane);
        zombies.push_back(zombie.get());
        return zombie;
    }
    std::unique_ptr<logic::Projectile> createProjectile(const logic::Shot& shot) override {
        std::unique_ptr<logic::Projectile> projectile = real.createProjectile(shot);
        projectiles.push_back(projectile.get());
        return projectile;
    }
    std::unique_ptr<logic::Sun> createSun(int id, logic::Vec2 position, float landingY) override {
        std::unique_ptr<logic::Sun> sun = real.createSun(id, position, landingY);
        suns.push_back(sun.get());
        return sun;
    }
    std::unique_ptr<logic::LawnMower> createLawnMower(int lane) override {
        std::unique_ptr<logic::LawnMower> mower = real.createLawnMower(lane);
        mowers.push_back(mower.get()); // not the owner: the World is
        return mower;
    }

    std::vector<logic::LawnMower*> mowers;
    std::vector<logic::Zombie*> zombies; // careful: a pointer is dangling once the World removed that zombie
    std::vector<logic::Projectile*> projectiles;
    std::vector<logic::Sun*> suns;

private:
    headless::HeadlessFactory real;
};

struct Setup {
    std::shared_ptr<const logic::Stats> stats;
    std::shared_ptr<SpyFactory> factory;
};

Setup makeSetup() {
    Setup setup;
    setup.stats = std::make_shared<const logic::Stats>(logic::ConfigLoader::loadStats("config/stats.json"));
    setup.factory = std::make_shared<SpyFactory>(setup.stats);
    return setup;
}

// THE START OF A LEVEL =============================================================================

void testStart() {
    const Setup setup = makeSetup();
    const World world{setup.stats, LevelConfig{}, setup.factory};

    check(world.getTick() == 0, "a new World starts at tick 0");
    check(setup.factory->mowers.size() == 5, "5 lawn mowers, made through the factory");
    bool everyLane = setup.factory->mowers.size() == 5;
    for (std::size_t lane = 0; lane < setup.factory->mowers.size(); ++lane) {
        everyLane = everyLane && setup.factory->mowers[lane]->getLane() == static_cast<int>(lane);
    }
    check(everyLane, "one mower per lane, lanes 0 to 4");
}

// OBSERVERS FOR EVERYTHING =========================================================================

// The mowers already exist when the Score signs up: addObserverToAll must still reach them.
void testObserverReachesExistingMowers() {
    const Setup setup = makeSetup();
    World world{setup.stats, LevelConfig{}, setup.factory};
    auto score = std::make_shared<RecordingObserver>();
    world.addObserverToAll(score);

    setup.factory->mowers[3]->trigger();
    check(score->count(EventType::MowerTriggered) == 1, "the Score hears a mower that existed before it signed up");
    check(score->first(EventType::MowerTriggered).lane == 3, "the right mower");
}

// Every observer of addObserverToAll hears it, not just the first.
void testTwoObservers() {
    const Setup setup = makeSetup();
    World world{setup.stats, LevelConfig{}, setup.factory};
    auto score = std::make_shared<RecordingObserver>();
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(score);
    world.addObserverToAll(trace);

    setup.factory->mowers[0]->trigger();
    check(score->count(EventType::MowerTriggered) == 1 && trace->count(EventType::MowerTriggered) == 1,
          "the Score and the trace both hear it");
}

// The World doesn't keep an observer alive (weak_ptr): once it is gone, nothing crashes.
void testObserverGone() {
    const Setup setup = makeSetup();
    World world{setup.stats, LevelConfig{}, setup.factory};
    auto score = std::make_shared<RecordingObserver>();
    std::weak_ptr<RecordingObserver> watch = score;
    world.addObserverToAll(score);
    score.reset();

    check(watch.expired(), "the World didn't keep the observer alive");
    setup.factory->mowers[1]->trigger();
    check(true, "triggering a mower after its observer is gone doesn't crash");
}

// MAKING ENTITIES DURING A TICK ====================================================================

// A shooter's shot becomes a projectile made through the factory, with the observers already on it.
void testSpawnProjectile() {
    const Setup setup = makeSetup();
    World world{setup.stats, LevelConfig{}, setup.factory};
    auto score = std::make_shared<RecordingObserver>();
    world.addObserverToAll(score);

    logic::Shot shot;
    shot.position = logic::Vec2{-0.2f, 0.4f};
    shot.lane = 3;
    shot.damage = 20;
    shot.type = logic::ProjectileType::Frozen;
    world.spawnProjectile(shot);

    check(setup.factory->projectiles.size() == 1, "spawnProjectile makes one projectile through the factory");
    if (setup.factory->projectiles.size() != 1) {
        return;
    }
    check(setup.factory->projectiles[0]->getLane() == 3, "from the shot");
    setup.factory->projectiles[0]->thaw(); // any event will do: does the observer hear it?
    check(score->count(EventType::StateChanged) == 1, "the new projectile already has the observers");
}

// A Sunflower's sun: SunCreated with the id, and the observers are on the sun itself too.
void testSpawnSun() {
    const Setup setup = makeSetup();
    World world{setup.stats, LevelConfig{}, setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);

    world.spawnSun(logic::Vec2{0.1f, 0.2f});
    check(trace->count(EventType::SunCreated) == 1, "spawnSun sends SunCreated");
    const logic::Event created = trace->first(EventType::SunCreated);
    check(created.entityId == 0, "the first sun has id 0");
    check(created.identifier == "Sun", "identifier Sun");
    check(tests::almostEqual(created.x, 0.1f) && tests::almostEqual(created.y, 0.2f), "where it was made");

    check(setup.factory->suns.size() == 1, "made through the factory");
    if (setup.factory->suns.size() != 1) {
        return;
    }
    check(setup.factory->suns[0]->getId() == 0, "the sun itself has the same id");
    check(setup.factory->suns[0]->isLanded(), "a Sunflower's sun lies still at once");
    setup.factory->suns[0]->collect();
    check(trace->count(EventType::SunCollected) == 1, "the new sun already has the observers");
}

// Every sun gets the next id: 0, 1, 2, ... (one counter, so ids never repeat).
void testSunIdsCount() {
    const Setup setup = makeSetup();
    World world{setup.stats, LevelConfig{}, setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);

    for (int i = 0; i < 3; ++i) {
        world.spawnSun(logic::Vec2{0.0f, 0.0f});
    }
    bool countsUp = setup.factory->suns.size() == 3;
    for (std::size_t i = 0; countsUp && i < 3; ++i) {
        countsUp = setup.factory->suns[i]->getId() == static_cast<int>(i);
    }
    check(countsUp, "three suns get ids 0, 1, 2");
    check(trace->count(EventType::SunCreated) == 3, "three SunCreated events");
}

// QUESTIONS ON AN EMPTY LAWN =======================================================================

// No zombies yet: nothing ahead, nothing hit (and no crash on an empty list or empty cells).
void testEmptyLawn() {
    const Setup setup = makeSetup();
    World world{setup.stats, LevelConfig{}, setup.factory};
    check(!world.hasZombieAhead(2, -1.0f), "no zombie ahead on an empty lawn");
    check(world.zombiesHitBy(*setup.factory->mowers[0]).empty(), "a mower hits nothing on an empty lawn");
    world.explode(logic::Cell{2, 4}, 1);
    check(true, "an explosion on an empty lawn doesn't crash");

    logic::Shot shot;
    shot.lane = 1;
    world.spawnProjectile(shot);
    if (!setup.factory->projectiles.empty()) {
        const logic::Projectile& pea = *setup.factory->projectiles[0];
        check(world.zombieHitBy(pea) == nullptr, "a pea hits no zombie on an empty lawn");
        check(world.plantPassedBy(pea) == nullptr, "and passes no plant (empty cells are skipped)");
    }
}

// ONE TICK =========================================================================================

void testTickCounts() {
    const Setup setup = makeSetup();
    World world{setup.stats, LevelConfig{}, setup.factory};
    for (int i = 0; i < 3; ++i) {
        world.update();
    }
    check(world.getTick() == 3, "three updates: tick 3");
}

// A new sun joins at the END of the tick: it isn't updated in the tick it was made, and from then on
// it is (its lifetime counts down until it disappears).
void testNewSunJoinsAtEndOfTick() {
    const Setup setup = makeSetup();
    World world{setup.stats, LevelConfig{}, setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    const int lifetime = setup.stats->sun.lifetime;

    world.spawnSun(logic::Vec2{0.0f, 0.0f}); // lies still at once
    for (int i = 0; i < lifetime; ++i) {
        world.update(); // the first update only adds it, then lifetime - 1 counts
    }
    check(trace->count(EventType::Died) == 0, "after 'lifetime' ticks the sun is still there (not updated in its first tick)");
    world.update();
    check(trace->count(EventType::Died) == 1, "one tick later it expires");
    world.update();
    world.update();
    check(trace->count(EventType::Died) == 1, "and it is gone: no second Died, no crash");
}

// A new pea only moves from the next tick on, then flies off the lawn and is removed.
void testProjectileFliesAndIsRemoved() {
    const Setup setup = makeSetup();
    World world{setup.stats, LevelConfig{}, setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);

    logic::Shot shot;
    shot.position = logic::Vec2{0.0f, 0.0f};
    shot.lane = 2;
    world.spawnProjectile(shot);
    world.update();
    check(trace->count(EventType::Moved) == 0, "in the tick it was made, the pea doesn't move yet");
    world.update();
    check(trace->count(EventType::Moved) == 1, "from the next tick on it moves");

    for (int i = 0; i < 1000 && trace->count(EventType::Died) == 0; ++i) {
        world.update();
    }
    check(trace->count(EventType::Died) == 1, "it leaves the lawn and dies");
    const int moves = trace->count(EventType::Moved);
    world.update();
    check(trace->count(EventType::Moved) == moves, "once it is removed it doesn't move anymore");
}

// A triggered mower drives every tick, the others wait; once off the lawn it is removed.
void testMowerDrivesAndIsRemoved() {
    const Setup setup = makeSetup();
    World world{setup.stats, LevelConfig{}, setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);

    setup.factory->mowers[2]->trigger();
    world.update();
    check(trace->count(EventType::Moved) == 1, "only the triggered mower moves");
    check(trace->first(EventType::Moved).lane == 2, "the one of lane 2");

    for (int i = 0; i < 1000 && trace->count(EventType::Died) == 0; ++i) {
        world.update();
    }
    check(trace->count(EventType::Died) == 1, "it drives off the lawn and is gone");
    const int moves = trace->count(EventType::Moved);
    world.update(); // the mower is destroyed now: don't touch setup.factory->mowers[2] anymore
    check(trace->count(EventType::Moved) == moves, "once removed it doesn't move anymore");
}

// WAVES ============================================================================================

logic::ZombieSpawn spawn(logic::ZombieType type, std::optional<int> lane) {
    logic::ZombieSpawn result;
    result.type = type;
    result.lane = lane;
    return result;
}

LevelConfig levelWith(std::vector<logic::Wave> waves) {
    LevelConfig level;
    level.waves = std::move(waves);
    return level;
}

logic::Wave wave(int time, std::vector<logic::ZombieSpawn> zombies) {
    logic::Wave result;
    result.time = time;
    result.zombies = std::move(zombies);
    return result;
}

// A wave comes at its tick, through the factory, with ZombieSpawned (type, lane, where).
void testWaveComes() {
    const Setup setup = makeSetup();
    World world{setup.stats, levelWith({wave(2, {spawn(logic::ZombieType::Conehead, 3)})}), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);

    world.update(); // tick 0
    world.update(); // tick 1
    check(trace->count(EventType::ZombieSpawned) == 0, "before its time: no zombie");
    world.update(); // tick 2
    check(trace->count(EventType::ZombieSpawned) == 1, "at its tick: ZombieSpawned");
    check(setup.factory->zombies.size() == 1, "made through the factory");
    if (trace->count(EventType::ZombieSpawned) == 1) {
        const logic::Event& spawned = trace->first(EventType::ZombieSpawned);
        check(spawned.identifier == "Conehead" && spawned.lane == 3, "the Conehead in lane 3");
        check(tests::almostEqual(spawned.y, Lawn::cellToWorld(logic::Cell{3, 0}).y), "in the middle of row 3");
        check(spawned.x > 1.0f, "it enters on the right, just next to the lawn");
    }
    for (int i = 0; i < 100; ++i) {
        world.update();
    }
    check(trace->count(EventType::ZombieSpawned) == 1, "a wave comes only once");
}

// It walks in the tick it entered already (spawnWaves is step 1), and the observers are on it.
void testWaveZombieWalksAtOnce() {
    const Setup setup = makeSetup();
    World world{setup.stats, levelWith({wave(0, {spawn(logic::ZombieType::Basic, 1)})}), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);

    world.update();
    check(trace->count(EventType::Moved) == 1, "the new zombie took its first step in the same tick");
    check(setup.factory->zombies.size() == 1 && setup.factory->zombies[0]->getHitbox().left() < 1.0f,
          "so it is (just) on the lawn after the first tick");
}

// A random lane: always 0-4, and the same seed gives the same lanes (replays!).
std::vector<int> randomLanes(unsigned int seed) {
    logic::Random::getInstance().seed(seed);
    const Setup setup = makeSetup();
    std::vector<logic::ZombieSpawn> zombies(20, spawn(logic::ZombieType::Basic, std::nullopt));
    World world{setup.stats, levelWith({wave(0, zombies)}), setup.factory};
    world.update();
    std::vector<int> lanes;
    for (const logic::Zombie* zombie : setup.factory->zombies) {
        lanes.push_back(zombie->getLane());
    }
    return lanes;
}

void testRandomLane() {
    const std::vector<int> first = randomLanes(42);
    check(first.size() == 20, "20 zombies with a random lane");
    bool inside = true;
    bool different = false;
    for (int lane : first) {
        inside = inside && lane >= 0 && lane < logic::ROWS;
        different = different || lane != first[0];
    }
    check(inside, "every random lane is 0-4");
    check(different, "and they are not all the same lane");
    check(randomLanes(42) == first, "the same seed: the same lanes");
}

// A fixed lane doesn't use Random: with or without a fixed zombie in front, the random lanes stay the same.
void testFixedLaneDoesNotDrawRandom() {
    logic::Random::getInstance().seed(7);
    const Setup a = makeSetup();
    World worldA{a.stats, levelWith({wave(0, {spawn(logic::ZombieType::Basic, std::nullopt)})}), a.factory};
    worldA.update();

    logic::Random::getInstance().seed(7);
    const Setup b = makeSetup();
    World worldB{b.stats,
                 levelWith({wave(0, {spawn(logic::ZombieType::Basic, 4), spawn(logic::ZombieType::Basic, std::nullopt)})}),
                 b.factory};
    worldB.update();

    check(a.factory->zombies.size() == 1 && b.factory->zombies.size() == 2
              && a.factory->zombies[0]->getLane() == b.factory->zombies[1]->getLane(),
          "a zombie with a fixed lane doesn't draw a random number");
}

// FIGHTS ===========================================================================================

// Runs the world until the observer heard an event of this type (at most maxTicks).
void runUntil(World& world, const RecordingObserver& observer, EventType type, int maxTicks = 5000) {
    for (int i = 0; i < maxTicks && observer.count(type) == 0; ++i) {
        world.update();
    }
}

logic::Shot peaIn(int lane, float x) {
    logic::Shot shot;
    shot.position = logic::Vec2{x, Lawn::cellToWorld(logic::Cell{lane, 0}).y};
    shot.lane = lane;
    shot.damage = 20;
    return shot;
}

// Two zombies in lane 2, the first one further in: a pea from the left hits that one (the leftmost).
void testPeaHitsLeftmostZombie() {
    const Setup setup = makeSetup();
    World world{setup.stats,
                levelWith({wave(0, {spawn(logic::ZombieType::Basic, 2)}), wave(120, {spawn(logic::ZombieType::Basic, 2)})}),
                setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    for (int i = 0; i <= 120; ++i) {
        world.update();
    }
    check(setup.factory->zombies.size() == 2, "two zombies in lane 2");
    if (setup.factory->zombies.size() != 2) {
        return;
    }
    auto front = std::make_shared<RecordingObserver>();
    auto back = std::make_shared<RecordingObserver>();
    setup.factory->zombies[0]->addObserver(front); // came first, so it is further left
    setup.factory->zombies[1]->addObserver(back);

    world.spawnProjectile(peaIn(2, -0.9f));
    runUntil(world, *front, EventType::Damaged);
    check(front->count(EventType::Damaged) == 1, "the leftmost zombie is hit");
    check(back->count(EventType::Damaged) == 0, "the one behind it is not");
}

// A pea in another lane flies past: lanes don't mix.
void testPeaOtherLaneMisses() {
    const Setup setup = makeSetup();
    World world{setup.stats, levelWith({wave(0, {spawn(logic::ZombieType::Basic, 1)})}), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    world.update();

    world.spawnProjectile(peaIn(2, -0.9f));
    runUntil(world, *trace, EventType::Died);
    check(trace->count(EventType::Damaged) == 0, "a pea in lane 2 doesn't hit a zombie in lane 1");
    check(trace->count(EventType::Died) == 1 && trace->first(EventType::Died).identifier != "Basic",
          "the pea flies off the lawn instead (the zombie lives)");
}

// hasZombieAhead: only in its own lane, and only to the right of x.
void testZombieAhead() {
    const Setup setup = makeSetup();
    World world{setup.stats, levelWith({wave(0, {spawn(logic::ZombieType::Basic, 2)})}), setup.factory};
    world.update();
    check(world.hasZombieAhead(2, -0.5f), "a zombie on the lawn in lane 2, right of -0.5: ahead");
    check(!world.hasZombieAhead(3, -0.5f), "but not in lane 3");
    check(!world.hasZombieAhead(2, 1.5f), "and not for something right of the zombie");
}

// explode kills the zombies whose centre is in the cells around it, with cause Explosion.
void testExplosion() {
    const Setup setup = makeSetup();
    World world{setup.stats,
                levelWith({wave(0, {spawn(logic::ZombieType::Basic, 0), spawn(logic::ZombieType::Basic, 2)})}),
                setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    world.update(); // tick 0: the wave comes
    if (setup.factory->zombies.size() != 2) {
        check(false, "two zombies came");
        return;
    }
    // walk until their centres are on the lawn (column 8)
    for (int i = 0; i < 5000 && !Lawn::worldToCell(setup.factory->zombies[0]->getPosition()).has_value(); ++i) {
        world.update();
    }
    check(Lawn::worldToCell(setup.factory->zombies[0]->getPosition()).has_value(), "the zombies walked onto the lawn");

    world.explode(logic::Cell{2, 8}, 0);
    check(trace->count(EventType::Died) == 1, "radius 0 in row 2: only the zombie of row 2 dies");
    check(trace->first(EventType::Died).lane == 2 && trace->first(EventType::Died).cause == logic::DeathCause::Explosion,
          "the zombie of row 2, by an explosion");

    world.explode(logic::Cell{1, 7}, 1);
    check(trace->count(EventType::Died) == 2, "radius 1 around (1, 7) reaches row 0 column 8 too");
    world.explode(logic::Cell{1, 7}, 1);
    check(trace->count(EventType::Died) == 2, "a dead zombie doesn't die twice");
}

// A triggered mower kills the zombie in its lane (cause LawnMower), not the one in another lane.
void testMowerKillsZombie() {
    const Setup setup = makeSetup();
    World world{setup.stats,
                levelWith({wave(0, {spawn(logic::ZombieType::Basic, 3), spawn(logic::ZombieType::Basic, 4)})}),
                setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    world.update();

    setup.factory->mowers[3]->trigger();
    runUntil(world, *trace, EventType::Died);
    check(trace->count(EventType::Died) >= 1, "something died");
    const logic::Event& died = trace->first(EventType::Died);
    check(died.identifier == "Basic" && died.lane == 3 && died.cause == logic::DeathCause::LawnMower,
          "the zombie of lane 3, by the mower");
    for (int i = 0; i < 1000; ++i) {
        world.update();
    }
    int zombiesDied = 0;
    for (const logic::Event& event : trace->received) {
        if (event.type == EventType::Died && event.identifier == "Basic") {
            ++zombiesDied;
        }
    }
    check(zombiesDied == 1, "the zombie of lane 4 is still alive");
}

// SKY SUN ==========================================================================================

LevelConfig levelWithSkySun(int interval) {
    LevelConfig level;
    level.skySunInterval = interval;
    return level;
}

void testNoSkySunWithIntervalZero() {
    const Setup setup = makeSetup();
    World world{setup.stats, levelWithSkySun(0), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    for (int i = 0; i < 2000; ++i) {
        world.update();
    }
    check(trace->count(EventType::SunCreated) == 0, "interval 0: no sun from the sky (and no division by 0)");
}

// The first one after one interval (tick 60), then every interval (tick 120), not at tick 0.
void testSkySunTiming() {
    const Setup setup = makeSetup();
    World world{setup.stats, levelWithSkySun(60), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);

    for (int i = 0; i < 60; ++i) {
        world.update(); // ticks 0-59
    }
    check(trace->count(EventType::SunCreated) == 0, "ticks 0-59: no sky sun yet (not at tick 0 either)");
    world.update(); // tick 60
    check(trace->count(EventType::SunCreated) == 1, "tick 60: the first sky sun");
    for (int i = 0; i < 60; ++i) {
        world.update(); // ticks 61-120
    }
    check(trace->count(EventType::SunCreated) == 2, "tick 120: the second one");
}

// It starts at the top of the lawn, within the lawn, falls, and lands in the middle of a row.
void testSkySunFallsAndLands() {
    const Setup setup = makeSetup();
    World world{setup.stats, levelWithSkySun(1), setup.factory};
    world.update(); // tick 0
    world.update(); // tick 1: a sky sun
    check(setup.factory->suns.size() == 1, "a sky sun, made through the factory");
    if (setup.factory->suns.empty()) {
        return;
    }
    const logic::Sun& sun = *setup.factory->suns[0];
    const float halfCell = logic::CELL_WIDTH / 2.0f;
    check(tests::almostEqual(sun.getPosition().y, -1.0f), "it starts at the top of the lawn (y = -1)");
    check(sun.getPosition().x >= -1.0f + halfCell && sun.getPosition().x <= 1.0f - halfCell,
          "at an x where it is completely on the lawn");
    check(!sun.isLanded(), "and it falls");

    for (int i = 0; i < 2000 && !sun.isLanded(); ++i) {
        world.update();
    }
    check(sun.isLanded(), "after a while it has landed");
    const std::optional<logic::Cell> cell = Lawn::worldToCell(sun.getPosition());
    check(cell.has_value() && tests::almostEqual(sun.getPosition().y, Lawn::cellToWorld(*cell).y),
          "exactly in the middle of a row");
}

// The same seed: the sky sun falls at the same place (replays).
logic::Vec2 skySunPlace(unsigned int seed) {
    logic::Random::getInstance().seed(seed);
    const Setup setup = makeSetup();
    World world{setup.stats, levelWithSkySun(1), setup.factory};
    world.update();
    world.update();
    return setup.factory->suns.empty() ? logic::Vec2{} : setup.factory->suns[0]->getPosition();
}

void testSkySunSameSeed() {
    const logic::Vec2 first = skySunPlace(5);
    const logic::Vec2 second = skySunPlace(5);
    check(tests::almostEqual(first.x, second.x), "the same seed: the sky sun falls at the same x");
}

// Sky sun and Sunflower sun share one id counter: ids never repeat.
void testSkySunSharesIds() {
    const Setup setup = makeSetup();
    World world{setup.stats, levelWithSkySun(1), setup.factory};
    world.spawnSun(logic::Vec2{0.0f, 0.0f}); // id 0
    world.update();
    world.update(); // a sky sun at tick 1: id 1
    check(setup.factory->suns.size() == 2 && setup.factory->suns[1]->getId() == 1,
          "the sky sun gets the next id after the Sunflower's sun");
}

} // namespace

int main() {
    try {
        testStart();
        testObserverReachesExistingMowers();
        testTwoObservers();
        testObserverGone();
        testSpawnProjectile();
        testSpawnSun();
        testSunIdsCount();
        testEmptyLawn();
        testTickCounts();
        testNewSunJoinsAtEndOfTick();
        testProjectileFliesAndIsRemoved();
        testMowerDrivesAndIsRemoved();
        testWaveComes();
        testWaveZombieWalksAtOnce();
        testRandomLane();
        testFixedLaneDoesNotDrawRandom();
        testPeaHitsLeftmostZombie();
        testPeaOtherLaneMisses();
        testZombieAhead();
        testExplosion();
        testMowerKillsZombie();
        testNoSkySunWithIntervalZero();
        testSkySunTiming();
        testSkySunFallsAndLands();
        testSkySunSameSeed();
        testSkySunSharesIds();
    } catch (const std::exception& error) {
        check(false, std::string("unexpected exception: ") + error.what());
    }
    return tests::result();
}
