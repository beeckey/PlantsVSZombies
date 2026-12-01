#include "logic/config/LevelConfig.h"
#include "logic/core/Event.h"
#include "logic/errors/InvalidActionError.h"
#include "logic/world/SeedBank.h"
#include "logic/world/World.h"
#include "tests/RecordingObserver.h"
#include "tests/SpyFactory.h"
#include "tests/TestHelpers.h"

#include <exception>
#include <functional>
#include <memory>
#include <optional>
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

// A level with Sunflower, Peashooter and Wall-nut (not the Cherry Bomb), and optionally zombies.
LevelConfig makeLevel(int startingSun, std::vector<logic::Wave> waves = {}) {
    LevelConfig level;
    level.startingSun = startingSun;
    level.availablePlants = {PlantType::Sunflower, PlantType::Peashooter, PlantType::WallNut};
    level.waves = std::move(waves);
    if (level.waves.empty()) {
        logic::Wave never; // an empty wave far away: otherwise the level is cleared in its first tick
        never.time = 1000000;
        level.waves.push_back(never);
    }
    return level;
}

logic::Wave basicIn(int lane, int time = 0) {
    logic::ZombieSpawn spawn;
    spawn.type = ZombieType::Basic;
    spawn.lane = lane;
    logic::Wave wave;
    wave.time = time;
    wave.zombies.push_back(spawn);
    return wave;
}

// What an action threw: nothing, or the message of an InvalidActionError.
struct ActionResult {
    bool threw = false;
    bool invalidAction = false;
    std::string message;
};

ActionResult tryAction(const std::function<void()>& action) {
    ActionResult result;
    try {
        action();
    } catch (const logic::InvalidActionError& error) {
        result.threw = true;
        result.invalidAction = true;
        result.message = error.what();
    } catch (const std::exception& error) {
        result.threw = true;
        result.message = error.what();
    }
    return result;
}

// The action must give an InvalidActionError with exactly this message.
void checkInvalid(const ActionResult& result, const std::string& expected, const std::string& name) {
    check(result.invalidAction, name + ": an InvalidActionError (got: " + (result.threw ? result.message : "nothing") + ")");
    check(result.message == expected, name + ": message '" + expected + "' (got '" + result.message + "')");
}

// Counts the events of this type with this identifier ("Basic", "Sunflower", ...).
int countOf(const RecordingObserver& observer, EventType type, std::string_view identifier) {
    int result = 0;
    for (const logic::Event& event : observer.received) {
        if (event.type == type && event.identifier == identifier) {
            ++result;
        }
    }
    return result;
}

// Runs until the observer heard this event from this identifier (at most maxTicks).
void runUntil(World& world, const RecordingObserver& observer, EventType type, std::string_view identifier,
              int maxTicks = 20000) {
    for (int i = 0; i < maxTicks && countOf(observer, type, identifier) == 0; ++i) {
        world.update();
    }
}

// PLANT ============================================================================================

void testPlant() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(150), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);

    const ActionResult result = tryAction([&] { world.plant(PlantType::Peashooter, Cell{2, 3}); });
    check(!result.threw, "a Peashooter on a free cell with enough sun (got: " + result.message + ")");
    check(world.getSeedBank().getSun() == 50, "it cost 100 of the 150 sun");
    check(setup.factory->plants.size() == 1, "made through the factory");
    check(trace->count(EventType::PlantPlaced) == 1, "PlantPlaced is sent");
    if (trace->count(EventType::PlantPlaced) == 1) {
        const logic::Event& placed = trace->first(EventType::PlantPlaced);
        check(placed.identifier == "Peashooter" && placed.lane == 2 && placed.column == 3,
              "with the plant, its row and its column");
        const logic::Vec2 centre = logic::Lawn::cellToWorld(Cell{2, 3});
        check(tests::almostEqual(placed.x, centre.x) && tests::almostEqual(placed.y, centre.y), "and where it stands");
    }
    check(world.getSeedBank().findPacket(PlantType::Peashooter)->ticksUntilReady > 0,
          "the Peashooter packet recharges now");
}

// The plant has the observers: a plant event reaches the trace.
void testPlantHasObservers() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(150), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    world.plant(PlantType::WallNut, Cell{0, 0});
    world.shovel(Cell{0, 0});
    check(countOf(*trace, EventType::Died, "WallNut") == 1, "the planted Wall-nut's own Died reaches the trace");
}

void testPlantErrors() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(150), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    world.plant(PlantType::WallNut, Cell{1, 1}); // 100 sun left

    checkInvalid(tryAction([&] { world.plant(PlantType::Sunflower, Cell{5, 0}); }), "cell (5, 0) is outside the lawn",
                 "row 5");
    checkInvalid(tryAction([&] { world.plant(PlantType::Sunflower, Cell{0, 9}); }), "cell (0, 9) is outside the lawn",
                 "column 9");
    checkInvalid(tryAction([&] { world.plant(PlantType::Sunflower, Cell{-1, 0}); }), "cell (-1, 0) is outside the lawn",
                 "row -1");
    checkInvalid(tryAction([&] { world.plant(PlantType::Sunflower, Cell{1, 1}); }), "cell (1, 1) is already taken",
                 "an occupied cell");
    checkInvalid(tryAction([&] { world.plant(PlantType::CherryBomb, Cell{3, 3}); }),
                 "CherryBomb is not available in this level", "a plant that isn't in the level");
    checkInvalid(tryAction([&] { world.plant(PlantType::WallNut, Cell{3, 3}); }), "WallNut is still recharging",
                 "a recharging packet");

    check(world.getSeedBank().getSun() == 100, "after all those errors: still 100 sun (nothing was paid)");
    check(trace->count(EventType::PlantPlaced) == 1, "and only the first plant was placed");
    check(setup.factory->plants.size() == 1, "and no plant was made for a failed action");
}

// The cell is checked before the sun: an occupied cell doesn't cost anything, even with enough sun.
void testCellBeforeSun() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(150), setup.factory};
    world.plant(PlantType::Sunflower, Cell{2, 2}); // 100 left
    (void)tryAction([&] { world.plant(PlantType::Peashooter, Cell{2, 2}); });
    check(world.getSeedBank().getSun() == 100, "an occupied cell: the Peashooter wasn't paid");
    check(world.getSeedBank().findPacket(PlantType::Peashooter)->ticksUntilReady == 0, "and its packet didn't start recharging");
}

void testNotEnoughSun() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(99), setup.factory};
    checkInvalid(tryAction([&] { world.plant(PlantType::Peashooter, Cell{0, 0}); }), "not enough sun for Peashooter",
                 "99 sun for a Peashooter");
}

// Step 9: the cooldown counts down every tick, also in the tick of planting.
void testCooldownInTheWorld() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(1000), setup.factory};
    world.plant(PlantType::Sunflower, Cell{0, 0});
    const int cooldown = setup.stats->plants.at(PlantType::Sunflower).cooldown;
    for (int i = 0; i < cooldown - 1; ++i) {
        world.update();
    }
    checkInvalid(tryAction([&] { world.plant(PlantType::Sunflower, Cell{0, 1}); }), "Sunflower is still recharging",
                 "one tick before the end of the cooldown");
    world.update();
    check(!tryAction([&] { world.plant(PlantType::Sunflower, Cell{0, 1}); }).threw,
          "'cooldown' ticks after planting: it can be planted again");
}

// SHOVEL ===========================================================================================

void testShovel() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(150), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    world.plant(PlantType::Sunflower, Cell{4, 8});

    check(!tryAction([&] { world.shovel(Cell{4, 8}); }).threw, "shoveling a plant works");
    check(countOf(*trace, EventType::Died, "Sunflower") == 1, "the plant dies (Died)");
    check(!tryAction([&] { world.plant(PlantType::Peashooter, Cell{4, 8}); }).threw,
          "the cell is free at once: in the same tick another plant can go there");
    check(world.getSeedBank().getSun() == 0, "shoveling gives no sun back");
}

void testShovelErrors() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(150), setup.factory};
    checkInvalid(tryAction([&] { world.shovel(Cell{2, 2}); }), "there is no plant in cell (2, 2)", "an empty cell");
    checkInvalid(tryAction([&] { world.shovel(Cell{7, 2}); }), "cell (7, 2) is outside the lawn", "outside the lawn");
    world.plant(PlantType::Sunflower, Cell{2, 2});
    world.shovel(Cell{2, 2});
    checkInvalid(tryAction([&] { world.shovel(Cell{2, 2}); }), "there is no plant in cell (2, 2)", "the same cell twice");
}

// COLLECT SUN ======================================================================================

void testCollectSun() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(0), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    world.spawnSun(logic::Vec2{0.0f, 0.0f}); // id 0
    world.update();                          // it joins the suns at the end of the tick

    check(!tryAction([&] { world.collectSun(0); }).threw, "collecting sun 0 works");
    check(world.getSeedBank().getSun() == setup.stats->sun.value, "its value goes to the sun counter");
    check(trace->count(EventType::SunCollected) == 1, "SunCollected is sent");

    checkInvalid(tryAction([&] { world.collectSun(0); }), "sun 0 does not exist",
                 "the same sun again in the same tick (it is collected, not yet removed)");
    world.update();
    checkInvalid(tryAction([&] { world.collectSun(0); }), "sun 0 does not exist", "and after it was removed");
    checkInvalid(tryAction([&] { world.collectSun(42); }), "sun 42 does not exist", "an id that never existed");
    check(world.getSeedBank().getSun() == setup.stats->sun.value, "failed collects add nothing");
}

void testExpiredSun() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(0), setup.factory};
    world.spawnSun(logic::Vec2{0.0f, 0.0f});
    for (int i = 0; i < setup.stats->sun.lifetime + 2; ++i) {
        world.update();
    }
    checkInvalid(tryAction([&] { world.collectSun(0); }), "sun 0 does not exist", "a sun that disappeared");
}

// FULL FIGHTS ======================================================================================

// A zombie eats a plant in its way, and then walks on.
void testZombieEatsPlant() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(150, {basicIn(2)}), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    world.plant(PlantType::WallNut, Cell{2, 7});

    runUntil(world, *trace, EventType::Damaged, "WallNut");
    check(countOf(*trace, EventType::Damaged, "WallNut") == 1, "the zombie reaches the Wall-nut and bites it");
    runUntil(world, *trace, EventType::Died, "WallNut", 200000);
    check(countOf(*trace, EventType::Died, "WallNut") == 1, "it eats the Wall-nut up");
    const int moves = countOf(*trace, EventType::Moved, "Basic");
    for (int i = 0; i < 10; ++i) {
        world.update();
    }
    check(countOf(*trace, EventType::Moved, "Basic") > moves, "and then walks on");
}

// A zombie in another lane walks past a plant.
void testZombieOtherLanePasses() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(150, {basicIn(1)}), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    world.plant(PlantType::WallNut, Cell{2, 7});
    for (int i = 0; i < 3000; ++i) {
        world.update();
    }
    check(countOf(*trace, EventType::Damaged, "WallNut") == 0, "a zombie in lane 1 doesn't eat a plant in lane 2");
}

// A Peashooter shoots a Basic zombie dead before it arrives.
void testPeashooterKillsZombie() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(150, {basicIn(3)}), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    world.plant(PlantType::Peashooter, Cell{3, 0});

    runUntil(world, *trace, EventType::Died, "Basic");
    check(countOf(*trace, EventType::Died, "Basic") == 1, "the zombie dies");
    if (countOf(*trace, EventType::Died, "Basic") == 1) {
        for (const logic::Event& event : trace->received) {
            if (event.type == EventType::Died && event.identifier == "Basic") {
                check(event.cause == logic::DeathCause::Plant, "killed by a plant (so the Score gives a reward)");
            }
        }
    }
    check(countOf(*trace, EventType::Damaged, "Peashooter") == 0, "the Peashooter was never bitten");
    check(trace->count(EventType::Shot) > 0, "it shot peas");
}

// A Peashooter doesn't shoot without a zombie in its lane.
void testPeashooterWaits() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(150, {basicIn(0)}), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    world.plant(PlantType::Peashooter, Cell{4, 0});
    for (int i = 0; i < 1000; ++i) {
        world.update();
    }
    check(trace->count(EventType::Shot) == 0, "no zombie in lane 4: no shots");
}

// A Sunflower makes sun that can be collected; it gets the next id.
void testSunflowerSunCanBeCollected() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(50), setup.factory};
    auto trace = std::make_shared<RecordingObserver>();
    world.addObserverToAll(trace);
    world.plant(PlantType::Sunflower, Cell{0, 0}); // 0 sun left

    runUntil(world, *trace, EventType::SunCreated, "Sun");
    check(trace->count(EventType::SunCreated) == 1, "the Sunflower made a sun");
    if (trace->count(EventType::SunCreated) != 1) {
        return;
    }
    const int id = trace->first(EventType::SunCreated).entityId;
    check(id == 0, "the first sun of the level: id 0");
    check(!tryAction([&] { world.collectSun(id); }).threw, "it can be collected right after the tick it was made");
    check(world.getSeedBank().getSun() == setup.stats->sun.value, "and the sun counter goes up");
}

// sunAt: which sun lies under a click (a question; collecting stays collectSun).
void testSunAt() {
    const Setup setup = makeSetup();
    World world{setup.stats, makeLevel(0), setup.factory};
    world.spawnSun(logic::Vec2{0.0f, 0.0f}); // id 0
    check(!world.sunAt(logic::Vec2{0.0f, 0.0f}).has_value(), "a sun made this tick can't be clicked yet (it joins at the end)");
    world.update();
    check(world.sunAt(logic::Vec2{0.0f, 0.0f}) == 0, "the middle of sun 0: sun 0");
    check(world.sunAt(logic::Vec2{0.02f, -0.02f}) == 0, "a bit off the middle, still on it: sun 0");
    check(!world.sunAt(logic::Vec2{0.5f, 0.0f}).has_value(), "far from it: no sun");

    world.spawnSun(logic::Vec2{0.0f, 0.0f}); // id 1, exactly on top of sun 0
    world.update();
    check(world.sunAt(logic::Vec2{0.0f, 0.0f}) == 1, "two suns on top of each other: the one made last (drawn on top)");

    world.collectSun(1);
    check(world.sunAt(logic::Vec2{0.0f, 0.0f}) == 0, "a collected sun can't be clicked anymore: the one below");
}

} // namespace

int main() {
    try {
        testPlant();
        testPlantHasObservers();
        testPlantErrors();
        testCellBeforeSun();
        testNotEnoughSun();
        testCooldownInTheWorld();
        testShovel();
        testShovelErrors();
        testCollectSun();
        testExpiredSun();
        testSunAt();
        testZombieEatsPlant();
        testZombieOtherLanePasses();
        testPeashooterKillsZombie();
        testPeashooterWaits();
        testSunflowerSunCanBeCollected();
    } catch (const std::exception& error) {
        check(false, std::string("unexpected exception: ") + error.what());
    }
    return tests::result();
}
