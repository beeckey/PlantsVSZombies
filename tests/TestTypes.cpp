#include "logic/core/Types.h"
#include "tests/TestHelpers.h"

#include <optional>

using logic::Cell;
using logic::PlantType;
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

void testPlantTypeFromName() {
    check(logic::plantTypeFromName("Sunflower") == PlantType::Sunflower, "name Sunflower");
    check(logic::plantTypeFromName("Peashooter") == PlantType::Peashooter, "name Peashooter");
    check(logic::plantTypeFromName("SnowPea") == PlantType::SnowPea, "name SnowPea");
    check(logic::plantTypeFromName("WallNut") == PlantType::WallNut, "name WallNut");
    check(logic::plantTypeFromName("PotatoMine") == PlantType::PotatoMine, "name PotatoMine");
    check(logic::plantTypeFromName("CherryBomb") == PlantType::CherryBomb, "name CherryBomb");
    check(logic::plantTypeFromName("Torchwood") == PlantType::Torchwood, "name Torchwood");
}

void testUnknownPlantNames() {
    check(!logic::plantTypeFromName("Wallnut").has_value(), "plant: wrong capital letter");
    check(!logic::plantTypeFromName("Repeater").has_value(), "plant: not in the game");
    check(!logic::plantTypeFromName("").has_value(), "plant: empty name");
    // A zombie name is not a plant name.
    check(!logic::plantTypeFromName("Basic").has_value(), "plant: zombie name");
}

void testPlantNameRoundTrip() {
    for (const logic::PlantName& entry : logic::plantNames) {
        check(logic::plantName(entry.type) == entry.name, "plant type to name: " + std::string(entry.name));
        check(logic::plantTypeFromName(logic::plantName(entry.type)) == entry.type,
              "plant name and back: " + std::string(entry.name));
    }
}

// Two cells are equal only when row and column are both equal.
void testCellEquality() {
    check(Cell{2, 3} == Cell{2, 3}, "same cell");
    check(!(Cell{2, 3} == Cell{3, 2}), "row and column swapped");
    check(!(Cell{2, 3} == Cell{2, 4}), "other column");
    check(Cell{} == Cell{0, 0}, "default cell is 0, 0");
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

// Vertical speeds (falling sun) use the cell height: 0.5 cells/s = 0.5 * (2/5) / 60 per tick.
void testVerticalSpeedConversion() {
    check(almostEqual(logic::verticalCellsPerSecondToWorldPerTick(0.5f), 0.5f * (2.0f / 5.0f) / 60.0f, 0.0000001f),
          "vertical speed 0.5 cells/s");
    // At 1 cell per second, a sun falls the 5 rows (2 world units) in 5 s = 300 ticks.
    check(almostEqual(logic::verticalCellsPerSecondToWorldPerTick(1.0f) * 300.0f, 2.0f), "falling over the 5 rows");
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
    testPlantTypeFromName();
    testUnknownPlantNames();
    testPlantNameRoundTrip();
    testCellEquality();
    testGridConstants();
    testSpeedConversion();
    testVerticalSpeedConversion();
    testSecondsToTicks();
    return tests::result();
}
