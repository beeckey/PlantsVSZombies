#include "logic/config/LevelConfig.h"
#include "logic/core/Event.h"
#include "logic/score/Score.h"
#include "logic/world/World.h"
#include "tests/RecordingObserver.h"
#include "tests/SpyFactory.h"
#include "tests/TestHelpers.h"

#include <cmath>
#include <exception>
#include <memory>
#include <string>
#include <vector>

using logic::Cell;
using logic::EventType;
using logic::LevelConfig;
using logic::PlantType;
using logic::World;
using logic::ZombieType;
using tests::check;
using tests::makeSetup;
using tests::RecordingObserver;
using tests::Setup;

namespace {

// HELPERS ==========================================================================================

logic::Wave wave(int time, std::vector<int> lanes) {
    logic::Wave result;
    result.time = time;
    for (int lane : lanes) {
        logic::ZombieSpawn spawn;
        spawn.type = ZombieType::Basic;
        spawn.lane = lane;
        result.zombies.push_back(spawn);
    }
    return result;
}

LevelConfig makeLevel(std::vector<logic::Wave> waves, int startingSun = 0) {
    LevelConfig level;
    level.startingSun = startingSun;
    level.availablePlants = {PlantType::Peashooter};
    level.waves = std::move(waves);
    return level;
}

int countOf(const RecordingObserver& observer, EventType type, std::string_view identifier) {
    int result = 0;
    for (const logic::Event& event : observer.received) {
        if (event.type == type && event.identifier == identifier) {
            ++result;
        }
    }
    return result;
}

// Runs until the level is over (or maxTicks).
void runToEnd(World& world, int maxTicks = 50000) {
    for (int i = 0; i < maxTicks && !world.isCleared() && !world.isLost(); ++i) {
        world.update();
    }
}

// How many ticks a Basic zombie needs to cross the whole lawn (and a bit), from the real stats.
int crossingTicks(const Setup& setup) {
    return static_cast<int>(std::ceil(2.3f / setup.stats->zombies.at(ZombieType::Basic).speed));
}

// THE LEFT SIDE ====================================================================================

// A zombie that gets through triggers the mower of its lane; the mower kills it (no reward).
void testZombieTriggersMower() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel({wave(0, {2})}), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);

    for (int i = 0; i < crossingTicks(setup) && trace->count(EventType::MowerTriggered) == 0; ++i) {
        world.update();
    }
    check(trace->count(EventType::MowerTriggered) == 1, "the zombie reached the left side: a mower is triggered");
    if (trace->count(EventType::MowerTriggered) == 1) {
        check(trace->first(EventType::MowerTriggered).lane == 2, "the mower of its own lane");
    }
    check(!world.isLost(), "that is not game over");

    runToEnd(world);
    check(countOf(*trace, EventType::Died, "Basic") == 1, "the mower kills the zombie");
    for (const logic::Event& event : trace->received) {
        if (event.type == EventType::Died && event.identifier == "Basic") {
            check(event.cause == logic::DeathCause::LawnMower, "by the mower (so no reward)");
        }
    }
    check(world.isCleared() && !world.isLost(), "it was the only zombie: the level is cleared");
    check(trace->count(EventType::LevelCleared) == 1 && trace->first(EventType::LevelCleared).value == 4,
          "LevelCleared once, with 4 unused mowers");
}

// A second zombie in a lane whose mower is used: it enters the house, game over.
void testSecondZombieIsGameOver() {
    const Setup setup = makeSetup();
    const int later = crossingTicks(setup) + 600; // after the first mower is long gone
    World world{setup.stats, makeLevel({wave(0, {1}), wave(later, {1})}), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);

    runToEnd(world, 3 * later);
    check(world.isLost(), "the second zombie reached the house: lost");
    check(!world.isCleared(), "and not cleared");
    check(trace->count(EventType::MowerTriggered) == 1, "the used mower isn't triggered again");
    check(trace->count(EventType::LevelCleared) == 0, "no LevelCleared");

    const int tick = world.getTick();
    const std::size_t events = trace->received.size();
    for (int i = 0; i < 100; ++i) {
        world.update();
    }
    check(world.getTick() == tick && trace->received.size() == events, "after game over update() does nothing anymore");
}

// Other lanes keep their mower: a zombie in lane 0 doesn't use the mower of lane 1.
void testOtherLaneKeepsItsMower() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel({wave(0, {0}), wave(10, {1})}), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    runToEnd(world);
    check(trace->count(EventType::MowerTriggered) == 2, "two lanes, two mowers");
    check(world.isCleared() && !world.isLost(), "each lane's own mower: no game over");
    check(trace->count(EventType::LevelCleared) == 1 && trace->first(EventType::LevelCleared).value == 3,
          "3 unused mowers left");
}

// Two zombies reach the left side in the same tick: the first triggers the mower, the second is in front
// of the driving mower too. That is not game over: the mower kills them both.
void testTwoZombiesAtOnceAreNotGameOver() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel({wave(0, {1, 1})}), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    runToEnd(world);
    check(!world.isLost(), "two zombies at the left side at once, one mower: not lost (the mower is driving)");
    check(world.isCleared() && countOf(*trace, EventType::Died, "Basic") == 2, "the mower kills both: cleared");
}

// A zombie that reaches the left side while the mower of its lane is still driving: not lost either.
void testZombieBehindDrivingMower() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel({wave(0, {3}), wave(5, {3})}), setup.factory};
    runToEnd(world);
    check(!world.isLost() && world.isCleared(), "a second zombie close behind the first: the driving mower gets it too");
}

// CLEARED ==========================================================================================

// All zombies killed by a Peashooter: cleared with all 5 mowers unused, then the World stands still.
void testClearedByPlants() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel({wave(0, {3})}, 100), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    world.plant(PlantType::Peashooter, Cell{3, 0});

    runToEnd(world);
    check(world.isCleared(), "the only zombie is shot dead: cleared");
    check(trace->count(EventType::MowerTriggered) == 0, "no mower was needed");
    check(trace->count(EventType::LevelCleared) == 1 && trace->first(EventType::LevelCleared).value == 5,
          "LevelCleared once, with 5 unused mowers");
    check(tests::almostEqual(world.getProgress(), 1.0f), "progress 1 once cleared");

    const int tick = world.getTick();
    for (int i = 0; i < 100; ++i) {
        world.update();
    }
    check(world.getTick() == tick, "after the level is cleared update() does nothing anymore");
    check(trace->count(EventType::LevelCleared) == 1, "and LevelCleared isn't sent again");
}

// Not cleared while a wave still has to come, even when no zombie is on the lawn.
void testNotClearedWhileWavesRemain() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel({wave(0, {3}), wave(100000, {0})}, 100), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    world.plant(PlantType::Peashooter, Cell{3, 0});

    for (int i = 0; i < 20000 && countOf(*trace, EventType::Died, "Basic") == 0; ++i) {
        world.update();
    }
    check(countOf(*trace, EventType::Died, "Basic") == 1, "the first zombie is dead");
    world.update();
    check(!world.isCleared(), "but the last wave hasn't come: not cleared");
}

// A level without waves is cleared in its first tick.
void testNoWaves() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel({}), setup.factory};
    check(!world.isCleared(), "not cleared before the first tick");
    world.update();
    check(world.isCleared(), "no waves, no zombies: cleared after the first tick");
}

// PROGRESS =========================================================================================

void testProgress() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel({wave(200, {}), wave(600, {0})}), setup.factory};
    check(tests::almostEqual(world.getProgress(), 0.0f), "tick 0: progress 0");
    for (int i = 0; i < 300; ++i) {
        world.update();
    }
    check(tests::almostEqual(world.getProgress(), 0.5f), "tick 300 of a last wave at 600: progress 0.5");
    for (int i = 0; i < 400; ++i) {
        world.update();
    }
    check(tests::almostEqual(world.getProgress(), 1.0f), "after the last wave: 1, never more");

    const Setup other = makeSetup();
    const World noWaves{other.stats, makeLevel({}), other.factory};
    check(tests::almostEqual(noWaves.getProgress(), 1.0f), "no waves: progress 1");
    const World atZero{other.stats, makeLevel({wave(0, {0})}), other.factory};
    check(tests::almostEqual(atZero.getProgress(), 1.0f), "a last wave at time 0: progress 1 (no division by 0)");
}

// THE SCORE IN A REAL LEVEL ========================================================================

// The Score signs up like any observer and hears the whole level: one Basic shot dead, cleared with 5 mowers.
void testScoreInALevel() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel({wave(0, {3})}, 100), setup.factory};
    auto score = std::make_shared<logic::Score>(setup.stats);
    world.addObserverToAll(score);
    world.plant(PlantType::Peashooter, Cell{3, 0});
    runToEnd(world);

    const logic::ScoreStats& points = setup.stats->score;
    const int expected = setup.stats->zombies.at(ZombieType::Basic).reward + points.levelCleared + 5 * points.unusedLawnMower;
    check(world.isCleared() && score->getScore() == expected,
          "a Basic killed + level cleared + 5 unused mowers (got " + std::to_string(score->getScore()) + ")");
}

// The score carries over: the same Score in a second World keeps counting.
void testScoreCarriesOver() {
    const Setup setup = makeSetup();
    auto score = std::make_shared<logic::Score>(setup.stats);
    {
        World first{setup.stats, makeLevel({wave(0, {2})}), setup.factory};
        first.addObserverToAll(score);
        runToEnd(first); // the mower kills the zombie: penalty, no reward, then cleared with 4
    }
    const int afterFirst = score->getScore();
    const logic::ScoreStats& points = setup.stats->score;
    check(afterFirst == points.lawnMowerTriggered + points.levelCleared + 4 * points.unusedLawnMower,
          "level 1: mower penalty + level bonus + 4 unused mowers (got " + std::to_string(afterFirst) + ")");

    World second{setup.stats, makeLevel({}), setup.factory};
    second.addObserverToAll(score);
    second.update();
    check(score->getScore() == afterFirst + points.levelCleared + 5 * points.unusedLawnMower,
          "level 2 adds to it: the score carries over");
}

} // namespace

int main() {
    try {
        testZombieTriggersMower();
        testSecondZombieIsGameOver();
        testOtherLaneKeepsItsMower();
        testTwoZombiesAtOnceAreNotGameOver();
        testZombieBehindDrivingMower();
        testClearedByPlants();
        testNotClearedWhileWavesRemain();
        testNoWaves();
        testProgress();
        testScoreInALevel();
        testScoreCarriesOver();
    } catch (const std::exception& error) {
        check(false, std::string("unexpected exception: ") + error.what());
    }
    return tests::result();
}
