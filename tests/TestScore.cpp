#include "logic/config/Stats.h"
#include "logic/core/Event.h"
#include "logic/core/Types.h"
#include "logic/score/Score.h"
#include "tests/TestHelpers.h"

#include <memory>
#include <string_view>

using logic::DeathCause;
using logic::Event;
using logic::EventType;
using logic::Score;
using logic::ZombieType;
using tests::check;

namespace {

// Made-up numbers, so every test is easy to follow (no file needed).
std::shared_ptr<const logic::Stats> makeStats() {
    logic::Stats stats;
    stats.zombies[ZombieType::Basic].reward = 100;
    stats.zombies[ZombieType::Conehead].reward = 200;
    stats.zombies[ZombieType::Buckethead].reward = 300;
    stats.zombies[ZombieType::PoleVaulting].reward = 250;
    stats.zombies[ZombieType::Newspaper].reward = 150;
    stats.score.sunCollected = 5;
    stats.score.lawnMowerTriggered = -500;
    stats.score.levelCleared = 1000;
    stats.score.unusedLawnMower = 250;
    return std::make_shared<const logic::Stats>(stats);
}

Event died(std::string_view identifier, DeathCause cause) {
    Event event;
    event.type = EventType::Died;
    event.identifier = identifier;
    event.cause = cause;
    return event;
}

Event ofType(EventType type, int value = 0) {
    Event event;
    event.type = type;
    event.value = value;
    return event;
}

// ZOMBIES ==========================================================================================

void testStartsAtZero() {
    const Score score{makeStats()};
    check(score.getScore() == 0, "a new score is 0");
}

void testZombieKilledByPlant() {
    Score score{makeStats()};
    score.onEvent(died("Basic", DeathCause::Plant));
    check(score.getScore() == 100, "a Basic killed by a plant: its reward (100)");
    score.onEvent(died("Buckethead", DeathCause::Plant));
    check(score.getScore() == 400, "a Buckethead: its own reward (+300)");
}

void testExplosionCounts() {
    Score score{makeStats()};
    score.onEvent(died("Conehead", DeathCause::Explosion));
    check(score.getScore() == 200, "killed by an explosion: also a reward (the player's plants)");
}

void testMowerKillGivesNothing() {
    Score score{makeStats()};
    score.onEvent(died("Newspaper", DeathCause::LawnMower));
    check(score.getScore() == 0, "killed by a lawn mower: no reward");
}

// Died also comes from plants, peas, suns and mowers: those give nothing.
void testOtherDeathsGiveNothing() {
    Score score{makeStats()};
    score.onEvent(died("Peashooter", DeathCause::Plant));
    score.onEvent(died("WallNut", DeathCause::Plant));
    score.onEvent(died("Sun", DeathCause::Plant));
    score.onEvent(died("Normal", DeathCause::Plant)); // a pea
    score.onEvent(died("LawnMower", DeathCause::Plant));
    score.onEvent(died("", DeathCause::Plant));
    check(score.getScore() == 0, "a dying plant, sun, pea or mower gives no points");
}

// THE OTHER EVENTS =================================================================================

void testSunCollected() {
    Score score{makeStats()};
    score.onEvent(ofType(EventType::SunCollected, 25)); // value = the sun's value, not the points
    check(score.getScore() == 5, "a collected sun: score.sun_collected (5), not the sun's value");
}

void testMowerPenalty() {
    Score score{makeStats()};
    score.onEvent(ofType(EventType::MowerTriggered));
    check(score.getScore() == -500, "a triggered mower: -500, the score may go below 0");
}

void testLevelCleared() {
    Score score{makeStats()};
    score.onEvent(ofType(EventType::LevelCleared, 3));
    check(score.getScore() == 1000 + 3 * 250, "a cleared level with 3 unused mowers: 1000 + 3 * 250");

    Score none{makeStats()};
    none.onEvent(ofType(EventType::LevelCleared, 0));
    check(none.getScore() == 1000, "all mowers used: only the level bonus");
}

// Every other event (Moved, Shot, Damaged, ...) gives nothing.
void testOtherEventsGiveNothing() {
    Score score{makeStats()};
    for (EventType type : {EventType::Moved, EventType::StateChanged, EventType::Damaged, EventType::ArmourLost,
                           EventType::SlowStarted, EventType::SlowEnded, EventType::Shot, EventType::Exploded,
                           EventType::ZombieSpawned, EventType::PlantPlaced, EventType::SunCreated}) {
        score.onEvent(ofType(type, 99));
    }
    check(score.getScore() == 0, "events that aren't about the score change nothing");
}

// A whole level: the modifiers add up.
void testTogether() {
    Score score{makeStats()};
    score.onEvent(ofType(EventType::SunCollected, 25));
    score.onEvent(ofType(EventType::SunCollected, 25));
    score.onEvent(died("Basic", DeathCause::Plant));
    score.onEvent(ofType(EventType::MowerTriggered));
    score.onEvent(died("Basic", DeathCause::LawnMower));
    score.onEvent(ofType(EventType::LevelCleared, 4));
    check(score.getScore() == 5 + 5 + 100 - 500 + 0 + 1000 + 4 * 250, "a whole level adds up");
}

} // namespace

int main() {
    testStartsAtZero();
    testZombieKilledByPlant();
    testExplosionCounts();
    testMowerKillGivesNothing();
    testOtherDeathsGiveNothing();
    testSunCollected();
    testMowerPenalty();
    testLevelCleared();
    testOtherEventsGiveNothing();
    testTogether();
    return tests::result();
}
