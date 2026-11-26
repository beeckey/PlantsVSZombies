#include "headless/HeadlessFactory.h"
#include "logic/config/ConfigLoader.h"
#include "logic/config/LevelConfig.h"
#include "logic/core/Event.h"
#include "logic/model/LawnMower.h"
#include "logic/model/Projectile.h"
#include "logic/model/Sun.h"
#include "logic/world/World.h"
#include "tests/RecordingObserver.h"
#include "tests/TestHelpers.h"

#include <exception>
#include <memory>
#include <string>
#include <vector>

using logic::EventType;
using logic::LevelConfig;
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
        return real.createZombie(type, lane);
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
    } catch (const std::exception& error) {
        check(false, std::string("unexpected exception: ") + error.what());
    }
    return tests::result();
}
