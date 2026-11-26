#include "headless/HeadlessFactory.h"
#include "logic/config/ConfigLoader.h"
#include "logic/config/LevelConfig.h"
#include "logic/core/Event.h"
#include "logic/model/LawnMower.h"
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
        return real.createProjectile(shot);
    }
    std::unique_ptr<logic::Sun> createSun(int id, logic::Vec2 position, float landingY) override {
        return real.createSun(id, position, landingY);
    }
    std::unique_ptr<logic::LawnMower> createLawnMower(int lane) override {
        std::unique_ptr<logic::LawnMower> mower = real.createLawnMower(lane);
        mowers.push_back(mower.get()); // not the owner: the World is
        return mower;
    }

    std::vector<logic::LawnMower*> mowers;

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

} // namespace

int main() {
    try {
        testStart();
        testObserverReachesExistingMowers();
        testTwoObservers();
        testObserverGone();
    } catch (const std::exception& error) {
        check(false, std::string("unexpected exception: ") + error.what());
    }
    return tests::result();
}
