#include "headless/SummaryObserver.h"
#include "headless/TraceObserver.h"
#include "logic/config/LevelConfig.h"
#include "logic/core/Event.h"
#include "logic/score/Score.h"
#include "logic/world/World.h"
#include "tests/SpyFactory.h"
#include "tests/TestHelpers.h"

#include <exception>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

using headless::SummaryObserver;
using headless::TraceObserver;
using logic::Event;
using logic::EventType;
using tests::check;

namespace {

// HELPERS ==========================================================================================

Event makeEvent(EventType type, std::string_view identifier = "", int lane = -1, int column = -1, int entityId = -1,
                logic::DeathCause cause = logic::DeathCause::Plant) {
    Event event;
    event.type = type;
    event.identifier = identifier;
    event.lane = lane;
    event.column = column;
    event.entityId = entityId;
    event.cause = cause;
    return event;
}

// The text the trace writes for these events at this tick.
std::string traceOf(int tick, const std::vector<Event>& events) {
    std::ostringstream out;
    TraceObserver trace{out};
    trace.setTick(tick);
    for (const Event& event : events) {
        trace.onEvent(event);
    }
    return out.str();
}

void checkTrace(const Event& event, const std::string& expected, const std::string& name) {
    const std::string got = traceOf(120, {event});
    check(got == expected, name + ": '" + expected + "' (got '" + got + "')");
}

logic::Wave basicsIn(int time, std::vector<int> lanes) {
    logic::Wave wave;
    wave.time = time;
    for (int lane : lanes) {
        logic::ZombieSpawn spawn;
        spawn.type = logic::ZombieType::Basic;
        spawn.lane = lane;
        wave.zombies.push_back(spawn);
    }
    return wave;
}

// TRACE ============================================================================================

void testTraceLines() {
    checkTrace(makeEvent(EventType::SunCreated, "Sun", -1, -1, 3), "120 sun 3 created\n", "sun created");
    checkTrace(makeEvent(EventType::ZombieSpawned, "Conehead", 2), "120 zombie Conehead spawned in lane 2\n",
               "zombie spawned");
    checkTrace(makeEvent(EventType::PlantPlaced, "Peashooter", 2, 3), "120 plant Peashooter placed at 2 3\n",
               "plant placed");
    checkTrace(makeEvent(EventType::Died, "WallNut", 4, 8), "120 plant WallNut destroyed at 4 8\n", "plant destroyed");
    checkTrace(makeEvent(EventType::Died, "Basic", 1), "120 zombie Basic killed in lane 1\n", "zombie killed");
    checkTrace(makeEvent(EventType::MowerTriggered, "LawnMower", 0), "120 lawn mower triggered in lane 0\n",
               "mower triggered");
}

void testTraceIgnoresTheRest() {
    const std::string got = traceOf(5, {makeEvent(EventType::Moved, "Basic", 1), makeEvent(EventType::Shot, "Peashooter", 1),
                                        makeEvent(EventType::Damaged, "Basic", 1), makeEvent(EventType::Died, "Sun"),
                                        makeEvent(EventType::Died, "Normal"), makeEvent(EventType::Died, "LawnMower", 2),
                                        makeEvent(EventType::SunCollected, "Sun", -1, -1, 0)});
    check(got.empty(), "moves, shots, damage and a dying sun, pea or mower print nothing (got '" + got + "')");
}

void testTraceTick() {
    std::ostringstream out;
    TraceObserver trace{out};
    trace.setTick(7);
    trace.onEvent(makeEvent(EventType::SunCreated, "Sun", -1, -1, 0));
    trace.setTick(250);
    trace.onEvent(makeEvent(EventType::SunCreated, "Sun", -1, -1, 1));
    check(out.str() == "7 sun 0 created\n250 sun 1 created\n", "every line starts with the tick set last");
}

// The trace in a real level: the first sky sun at tick 60.
void testTraceInALevel() {
    const tests::Setup setup = tests::makeSetup();
    logic::LevelConfig level;
    level.skySunInterval = 60;
    level.waves.push_back(basicsIn(1000000, {}));
    logic::World world{setup.stats, level, setup.factory};
    std::ostringstream out;
    auto trace = std::make_shared<TraceObserver>(out);
    world.addObserverToAll(trace);
    for (int i = 0; i <= 60; ++i) {
        trace->setTick(world.getTick());
        world.update();
    }
    check(out.str() == "60 sun 0 created\n", "the first sky sun with its tick and id (got '" + out.str() + "')");
}

// SUMMARY ==========================================================================================

// Counting from events: every zombie death counts (mowers too), plants etc. don't.
void testSummaryCounts() {
    const tests::Setup setup = tests::makeSetup();
    logic::LevelConfig level;
    level.startingSun = 75;
    const logic::World world{setup.stats, level, setup.factory};
    const logic::Score score{setup.stats};

    SummaryObserver summary;
    summary.onEvent(makeEvent(EventType::Died, "Basic", 0, -1, -1, logic::DeathCause::Plant));
    summary.onEvent(makeEvent(EventType::Died, "Basic", 1, -1, -1, logic::DeathCause::LawnMower));
    summary.onEvent(makeEvent(EventType::Died, "Buckethead", 2, -1, -1, logic::DeathCause::Explosion));
    summary.onEvent(makeEvent(EventType::Died, "Peashooter", 2, 3));
    summary.onEvent(makeEvent(EventType::Died, "Sun"));
    summary.onEvent(makeEvent(EventType::MowerTriggered, "LawnMower", 4));
    summary.onEvent(makeEvent(EventType::MowerTriggered, "LawnMower", 1));

    std::ostringstream out;
    summary.print(out, world, score);
    const std::string expected = "result: lost\n"
                                 "ticks: 0\n"
                                 "score: 0\n"
                                 "sun: 75\n"
                                 "killed Basic: 2\n"
                                 "killed Conehead: 0\n"
                                 "killed Buckethead: 1\n"
                                 "killed PoleVaulting: 0\n"
                                 "killed Newspaper: 0\n"
                                 "lawn_mowers_used: 1 4\n";
    check(out.str() == expected, "the summary, letter for letter (got:\n" + out.str() + ")");
}

void testSummaryNoMowers() {
    const tests::Setup setup = tests::makeSetup();
    const logic::World world{setup.stats, logic::LevelConfig{}, setup.factory};
    const logic::Score score{setup.stats};
    const SummaryObserver summary;
    std::ostringstream out;
    summary.print(out, world, score);
    check(out.str().ends_with("killed Newspaper: 0\nlawn_mowers_used: none\n"), "no mower used: none (got:\n" + out.str() + ")");
}

// A whole level: one Basic shot dead by a Peashooter, won.
void testSummaryOfAWonLevel() {
    const tests::Setup setup = tests::makeSetup();
    logic::LevelConfig level;
    level.startingSun = 150;
    level.availablePlants = {logic::PlantType::Peashooter};
    level.waves.push_back(basicsIn(0, {2}));
    logic::World world{setup.stats, level, setup.factory};
    auto score = std::make_shared<logic::Score>(setup.stats);
    auto summary = std::make_shared<SummaryObserver>();
    world.addObserverToAll(score);
    world.addObserverToAll(summary);
    world.plant(logic::PlantType::Peashooter, logic::Cell{2, 0});
    for (int i = 0; i < 50000 && !world.isCleared() && !world.isLost(); ++i) {
        world.update();
    }

    std::ostringstream out;
    summary->print(out, world, *score);
    const std::string text = out.str();
    check(text.starts_with("result: won\nticks: " + std::to_string(world.getTick()) + "\nscore: "
                           + std::to_string(score->getScore()) + "\nsun: 50\nkilled Basic: 1\n"),
          "won, the ticks played, the score, 50 sun left and the Basic (got:\n" + text + ")");
    check(text.ends_with("lawn_mowers_used: none\n"), "no mower used");
}

} // namespace

int main() {
    try {
        testTraceLines();
        testTraceIgnoresTheRest();
        testTraceTick();
        testTraceInALevel();
        testSummaryCounts();
        testSummaryNoMowers();
        testSummaryOfAWonLevel();
    } catch (const std::exception& error) {
        check(false, std::string("unexpected exception: ") + error.what());
    }
    return tests::result();
}
