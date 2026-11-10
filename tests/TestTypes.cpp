#include "logic/core/Types.h"
#include "tests/TestHelpers.h"

#include <optional>

using logic::ZombieType;
using tests::almostEqual;
using tests::check;

namespace {

void testZombieTypeFromName() {
    check(logic::zombieTypeFromName("Basic") == ZombieType::Basic, "name Basic");
    check(logic::zombieTypeFromName("Conehead") == ZombieType::Conehead, "name Conehead");
    check(logic::zombieTypeFromName("Buckethead") == ZombieType::Buckethead, "name Buckethead");
    check(logic::zombieTypeFromName("PoleVaulting") == ZombieType::PoleVaulting, "name PoleVaulting");
    check(logic::zombieTypeFromName("Newspaper") == ZombieType::Newspaper, "name Newspaper");
}

// Unknown names give an empty optional; the identifiers are case-sensitive.
void testUnknownNames() {
    check(!logic::zombieTypeFromName("Basik").has_value(), "unknown name");
    check(!logic::zombieTypeFromName("Polevaulting").has_value(), "wrong capital letter");
    check(!logic::zombieTypeFromName("basic").has_value(), "lowercase name");
    check(!logic::zombieTypeFromName("").has_value(), "empty name");
}

// Every type translates to a name and back to the same type.
void testZombieNameRoundTrip() {
    for (const logic::ZombieName& entry : logic::zombieNames) {
        check(logic::zombieName(entry.type) == entry.name, "type to name: " + std::string(entry.name));
        check(logic::zombieTypeFromName(logic::zombieName(entry.type)) == entry.type,
              "name and back: " + std::string(entry.name));
    }
}

void testGridConstants() {
    // The cells together are exactly as wide and high as the world (2).
    check(almostEqual(logic::CELL_WIDTH * logic::COLUMNS, 2.0f), "columns fill the width");
    check(almostEqual(logic::CELL_HEIGHT * logic::ROWS, 2.0f), "rows fill the height");
}

void testSpeedConversion() {
    // 0.2 cells per second = 0.2 * (2/9) / 60 world units per tick.
    check(almostEqual(logic::cellsPerSecondToWorldPerTick(0.2f), 0.2f * (2.0f / 9.0f) / 60.0f, 0.0000001f),
          "speed 0.2 cells/s");
    check(almostEqual(logic::cellsPerSecondToWorldPerTick(0.0f), 0.0f, 0.0000001f), "speed 0");

    // A zombie at 0.2 cells per second crosses the 9 columns in 45 s = 2700 ticks, which is 2 world units.
    check(almostEqual(logic::cellsPerSecondToWorldPerTick(0.2f) * 2700.0f, 2.0f), "crossing the lawn");
}

void testSecondsToTicks() {
    check(logic::secondsToTicks(0.5f) == 30, "0.5 s");
    check(logic::secondsToTicks(0.25f) == 15, "0.25 s");
    check(logic::secondsToTicks(1.2f) == 72, "1.2 s");
    check(logic::secondsToTicks(10.0f) == 600, "10 s");
    check(logic::secondsToTicks(0.0f) == 0, "0 s");

    // Rounded to the nearest tick: 30.4 ticks -> 30, 30.6 ticks -> 31.
    check(logic::secondsToTicks(30.4f / 60.0f) == 30, "rounds down");
    check(logic::secondsToTicks(30.6f / 60.0f) == 31, "rounds up");
}

} // namespace

int main() {
    testZombieTypeFromName();
    testUnknownNames();
    testZombieNameRoundTrip();
    testGridConstants();
    testSpeedConversion();
    testSecondsToTicks();
    return tests::result();
}
