#include "logic/config/LevelConfig.h"
#include "logic/core/Types.h"
#include "logic/world/WaveSpawner.h"
#include "tests/TestHelpers.h"

#include <vector>

using logic::Wave;
using logic::WaveSpawner;
using logic::ZombieSpawn;
using logic::ZombieType;
using tests::check;

namespace {

Wave makeWave(int time, std::vector<ZombieSpawn> zombies) {
    Wave wave;
    wave.time = time;
    wave.zombies = std::move(zombies);
    return wave;
}

ZombieSpawn spawn(ZombieType type, std::optional<int> lane) {
    ZombieSpawn result;
    result.type = type;
    result.lane = lane;
    return result;
}

// Three waves: tick 100 (one Basic, lane 2), tick 200 (a Conehead in a random lane and a Buckethead in lane 0),
// tick 300 (a Newspaper in lane 4).
WaveSpawner makeSpawner() {
    std::vector<Wave> waves;
    waves.push_back(makeWave(100, {spawn(ZombieType::Basic, 2)}));
    waves.push_back(makeWave(200, {spawn(ZombieType::Conehead, std::nullopt), spawn(ZombieType::Buckethead, 0)}));
    waves.push_back(makeWave(300, {spawn(ZombieType::Newspaper, 4)}));
    return WaveSpawner{waves};
}

// BEFORE, AT AND AFTER THE TIME ====================================================================

void testNothingBeforeTheTime() {
    WaveSpawner spawner = makeSpawner();
    check(spawner.spawnsAt(0).empty(), "tick 0: nothing yet");
    check(spawner.spawnsAt(99).empty(), "tick 99: still nothing");
    check(!spawner.isFinished(), "not finished before the first wave");
}

void testWaveAtItsTime() {
    WaveSpawner spawner = makeSpawner();
    const std::vector<ZombieSpawn> spawns = spawner.spawnsAt(100);
    check(spawns.size() == 1, "tick 100: the first wave (1 zombie)");
    if (spawns.size() == 1) {
        check(spawns[0].type == ZombieType::Basic && spawns[0].lane == 2, "a Basic in lane 2");
    }
}

// Every wave comes once: asking again at the same or a later tick doesn't give it again.
void testOnlyOnce() {
    WaveSpawner spawner = makeSpawner();
    (void)spawner.spawnsAt(100);
    check(spawner.spawnsAt(100).empty(), "the same tick again: nothing (the wave already came)");
    check(spawner.spawnsAt(150).empty(), "a later tick before the next wave: nothing");
}

// The zombies of a wave come in the order of the file, a random lane stays empty (the World picks).
void testOrderAndRandomLane() {
    WaveSpawner spawner = makeSpawner();
    (void)spawner.spawnsAt(100);
    const std::vector<ZombieSpawn> spawns = spawner.spawnsAt(200);
    check(spawns.size() == 2, "tick 200: the second wave (2 zombies)");
    if (spawns.size() == 2) {
        check(spawns[0].type == ZombieType::Conehead && !spawns[0].lane.has_value(), "first the Conehead, random lane");
        check(spawns[1].type == ZombieType::Buckethead && spawns[1].lane == 0, "then the Buckethead in lane 0");
    }
}

// time <= tick: a wave is never skipped, even if the tick is already past it. All waves that are due come together.
void testLateTickGivesEverythingDue() {
    WaveSpawner spawner = makeSpawner();
    const std::vector<ZombieSpawn> spawns = spawner.spawnsAt(250);
    check(spawns.size() == 3, "tick 250 straight away: the first two waves together (1 + 2 zombies)");
    if (spawns.size() == 3) {
        check(spawns[0].type == ZombieType::Basic && spawns[2].type == ZombieType::Buckethead,
              "in order: wave 0 before wave 1");
    }
    check(!spawner.isFinished(), "wave 2 hasn't come yet");
}

void testTwoWavesAtTheSameTick() {
    std::vector<Wave> waves;
    waves.push_back(makeWave(60, {spawn(ZombieType::Basic, 1)}));
    waves.push_back(makeWave(60, {spawn(ZombieType::Conehead, 3)}));
    WaveSpawner spawner{waves};
    check(spawner.spawnsAt(60).size() == 2, "two waves at tick 60: both come at once");
    check(spawner.isFinished(), "and then all waves have come");
}

void testWaveAtTickZero() {
    std::vector<Wave> waves;
    waves.push_back(makeWave(0, {spawn(ZombieType::Basic, 0)}));
    WaveSpawner spawner{waves};
    check(spawner.spawnsAt(0).size() == 1, "a wave at time 0 comes on tick 0");
}

void testEmptyWave() {
    std::vector<Wave> waves;
    waves.push_back(makeWave(10, {}));
    waves.push_back(makeWave(20, {spawn(ZombieType::Basic, 0)}));
    WaveSpawner spawner{waves};
    check(spawner.spawnsAt(10).empty(), "an empty wave gives no zombies");
    check(spawner.spawnsAt(20).size() == 1, "but it doesn't block the next wave");
}

// FINISHED =========================================================================================

void testFinished() {
    WaveSpawner spawner = makeSpawner();
    (void)spawner.spawnsAt(299);
    check(!spawner.isFinished(), "tick 299: the last wave is still to come");
    (void)spawner.spawnsAt(300);
    check(spawner.isFinished(), "tick 300: every wave has come");
    check(spawner.spawnsAt(1000).empty(), "after that: nothing anymore");
}

void testNoWaves() {
    WaveSpawner spawner{std::vector<Wave>{}};
    check(spawner.isFinished(), "a level without waves is finished at once");
    check(spawner.spawnsAt(0).empty(), "and gives nothing");
}

} // namespace

int main() {
    testNothingBeforeTheTime();
    testWaveAtItsTime();
    testOnlyOnce();
    testOrderAndRandomLane();
    testLateTickGivesEverythingDue();
    testTwoWavesAtTheSameTick();
    testWaveAtTickZero();
    testEmptyWave();
    testFinished();
    testNoWaves();
    return tests::result();
}
