#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/model/Plant.h"
#include "logic/world/Lawn.h"
#include "logic/world/WorldContext.h"
#include "tests/TestHelpers.h"

#include <memory>
#include <optional>
#include <vector>

using logic::Cell;
using logic::Lawn;
using logic::Plant;
using logic::Vec2;
using tests::almostEqual;
using tests::check;

namespace {

// Counts destroyed plants, to check that the Lawn really owns (and deletes) them.
int destroyedPlants = 0;

// Plant is abstract, so the tests need a small subclass.
class TestPlant : public Plant {
public:
    explicit TestPlant(Cell cell) : Plant(logic::PlantType::WallNut, Lawn::cellToWorld(cell), 0.2f, 0.3f, cell, makeStats()) {}
    ~TestPlant() override { ++destroyedPlants; }

    void update(logic::WorldContext& /*context*/) override {}

private:
    static logic::PlantStats makeStats() {
        logic::PlantStats stats;
        stats.health = 300;
        return stats;
    }
};

std::unique_ptr<Plant> makePlant(Cell cell) {
    return std::make_unique<TestPlant>(cell);
}

// isInside ========================================================================================

void testIsInside() {
    check(Lawn::isInside(Cell{0, 0}), "top left corner inside");
    check(Lawn::isInside(Cell{4, 8}), "bottom right corner inside");
    check(Lawn::isInside(Cell{2, 4}), "middle inside");
    check(!Lawn::isInside(Cell{-1, 0}), "row -1 outside");
    check(!Lawn::isInside(Cell{0, -1}), "column -1 outside");
    check(!Lawn::isInside(Cell{5, 0}), "row 5 outside");
    check(!Lawn::isInside(Cell{0, 9}), "column 9 outside");
}

// cellToWorld =====================================================================================

void testCellToWorld() {
    // The middle cell lies exactly in the middle of the world.
    const Vec2 middle = Lawn::cellToWorld(Cell{2, 4});
    check(almostEqual(middle.x, 0.0f), "middle cell x = 0");
    check(almostEqual(middle.y, 0.0f), "middle cell y = 0");

    // Top left: half a cell from the edge (-1).
    const Vec2 topLeft = Lawn::cellToWorld(Cell{0, 0});
    check(almostEqual(topLeft.x, -1.0f + logic::CELL_WIDTH / 2.0f), "top left x");
    check(almostEqual(topLeft.y, -1.0f + logic::CELL_HEIGHT / 2.0f), "top left y");

    // Bottom right: half a cell from the edge (1).
    const Vec2 bottomRight = Lawn::cellToWorld(Cell{4, 8});
    check(almostEqual(bottomRight.x, 1.0f - logic::CELL_WIDTH / 2.0f), "bottom right x");
    check(almostEqual(bottomRight.y, 1.0f - logic::CELL_HEIGHT / 2.0f), "bottom right y");

    // A higher row number lies lower on the screen (y grows downwards).
    check(Lawn::cellToWorld(Cell{3, 0}).y > Lawn::cellToWorld(Cell{1, 0}).y, "row 3 below row 1");
}

// worldToCell =====================================================================================

void testWorldToCell() {
    check(Lawn::worldToCell(Vec2{0.0f, 0.0f}) == Cell{2, 4}, "world middle is cell 2, 4");
    check(Lawn::worldToCell(Vec2{-0.99f, -0.99f}) == Cell{0, 0}, "near top left corner");
    check(Lawn::worldToCell(Vec2{0.99f, 0.99f}) == Cell{4, 8}, "near bottom right corner");
    check(Lawn::worldToCell(Vec2{-1.0f, -1.0f}) == Cell{0, 0}, "exactly on the top left edge");
}

// Outside the lawn: nullopt. Just left of the edge checks the floor (a cast would give column 0).
void testWorldToCellOutside() {
    check(!Lawn::worldToCell(Vec2{-1.01f, 0.0f}).has_value(), "just left of the lawn");
    check(!Lawn::worldToCell(Vec2{-1.0001f, 0.0f}).has_value(), "a tiny bit left of the lawn");
    check(!Lawn::worldToCell(Vec2{1.0f, 0.0f}).has_value(), "exactly on the right edge");
    check(!Lawn::worldToCell(Vec2{0.0f, -1.5f}).has_value(), "above the lawn");
    check(!Lawn::worldToCell(Vec2{0.0f, 1.5f}).has_value(), "below the lawn");
}

// The centre of every cell gives that same cell back.
void testRoundTrip() {
    bool allCorrect = true;
    for (int row = 0; row < logic::ROWS; ++row) {
        for (int column = 0; column < logic::COLUMNS; ++column) {
            const Cell cell{row, column};
            if (Lawn::worldToCell(Lawn::cellToWorld(cell)) != cell) {
                allCorrect = false;
            }
        }
    }
    check(allCorrect, "cellToWorld and back gives the same cell for all 45 cells");
}

// plantAt, place and remove =======================================================================

void testEmptyLawn() {
    const Lawn lawn;
    bool allEmpty = true;
    for (int row = 0; row < logic::ROWS; ++row) {
        for (int column = 0; column < logic::COLUMNS; ++column) {
            if (lawn.plantAt(Cell{row, column}) != nullptr) {
                allEmpty = false;
            }
        }
    }
    check(allEmpty, "a new lawn is empty");
    check(lawn.plantAt(Cell{-1, 0}) == nullptr, "plantAt outside the lawn");
    check(lawn.plantAt(Cell{0, 9}) == nullptr, "plantAt column 9");
}

void testPlace() {
    Lawn lawn;
    std::unique_ptr<Plant> plant = makePlant(Cell{1, 3});
    Plant* address = plant.get();
    lawn.place(Cell{1, 3}, std::move(plant));

    check(lawn.plantAt(Cell{1, 3}) == address, "plantAt gives the placed plant");
    check(lawn.plantAt(Cell{1, 3})->getCell() == Cell{1, 3}, "the plant knows its cell");
    check(lawn.plantAt(Cell{1, 4}) == nullptr, "the next cell is still empty");
    check(lawn.plantAt(Cell{3, 1}) == nullptr, "row and column swapped is still empty");
    check(plant == nullptr, "the caller no longer owns the plant");
}

void testRemove() {
    destroyedPlants = 0;
    Lawn lawn;
    lawn.place(Cell{2, 2}, makePlant(Cell{2, 2}));
    lawn.remove(Cell{2, 2});
    check(lawn.plantAt(Cell{2, 2}) == nullptr, "cell empty after remove");
    check(destroyedPlants == 1, "remove destroys the plant");

    // Removing from an empty cell or outside the lawn does nothing (and doesn't crash).
    lawn.remove(Cell{2, 2});
    lawn.remove(Cell{-1, 20});
    check(destroyedPlants == 1, "removing nothing destroys nothing");
}

// Placing outside the lawn does nothing: the plant isn't moved, so the caller still owns it.
void testPlaceOutside() {
    Lawn lawn;
    std::unique_ptr<Plant> plant = makePlant(Cell{0, 0});
    lawn.place(Cell{5, 0}, std::move(plant));
    check(plant != nullptr, "plant outside the lawn stays with the caller");
}

// Placing on an occupied cell replaces the old plant. World must check this before placing.
void testPlaceOnOccupiedCell() {
    destroyedPlants = 0;
    Lawn lawn;
    lawn.place(Cell{0, 0}, makePlant(Cell{0, 0}));
    std::unique_ptr<Plant> second = makePlant(Cell{0, 0});
    Plant* secondAddress = second.get();
    lawn.place(Cell{0, 0}, std::move(second));
    check(lawn.plantAt(Cell{0, 0}) == secondAddress, "the new plant replaces the old one");
    check(destroyedPlants == 1, "the old plant is destroyed");
}

// When the lawn is destroyed, so are its plants.
void testLawnOwnsPlants() {
    destroyedPlants = 0;
    {
        Lawn lawn;
        lawn.place(Cell{0, 0}, makePlant(Cell{0, 0}));
        lawn.place(Cell{4, 8}, makePlant(Cell{4, 8}));
        lawn.place(Cell{2, 5}, makePlant(Cell{2, 5}));
    }
    check(destroyedPlants == 3, "destroying the lawn destroys its 3 plants");
}

// forEachPlant ====================================================================================

// Row by row, and left to right within a row, whatever order they were planted in.
void testForEachPlantOrder() {
    Lawn lawn;
    lawn.place(Cell{3, 1}, makePlant(Cell{3, 1}));
    lawn.place(Cell{0, 5}, makePlant(Cell{0, 5}));
    lawn.place(Cell{4, 8}, makePlant(Cell{4, 8}));
    lawn.place(Cell{0, 2}, makePlant(Cell{0, 2}));

    std::vector<Cell> visited;
    lawn.forEachPlant([&](Plant& plant) { visited.push_back(plant.getCell()); });

    check(visited.size() == 4, "visits the 4 plants");
    if (visited.size() == 4) {
        check(visited[0] == Cell{0, 2}, "1st: row 0, column 2");
        check(visited[1] == Cell{0, 5}, "2nd: row 0, column 5");
        check(visited[2] == Cell{3, 1}, "3rd: row 3, column 1");
        check(visited[3] == Cell{4, 8}, "4th: row 4, column 8");
    }
}

void testForEachPlantEmpty() {
    Lawn lawn;
    int count = 0;
    lawn.forEachPlant([&](Plant&) { ++count; });
    check(count == 0, "no plants, action never called");
}

// The action gets the real plants, not copies.
void testForEachPlantChangesPlants() {
    Lawn lawn;
    lawn.place(Cell{0, 0}, makePlant(Cell{0, 0}));
    lawn.place(Cell{1, 1}, makePlant(Cell{1, 1}));
    lawn.forEachPlant([](Plant& plant) { plant.takeDamage(1000); });
    check(lawn.plantAt(Cell{0, 0})->isDead(), "first plant took the damage");
    check(lawn.plantAt(Cell{1, 1})->isDead(), "second plant took the damage");
}

} // namespace

int main() {
    testIsInside();
    testCellToWorld();
    testWorldToCell();
    testWorldToCellOutside();
    testRoundTrip();
    testEmptyLawn();
    testPlace();
    testRemove();
    testPlaceOutside();
    testPlaceOnOccupiedCell();
    testLawnOwnsPlants();
    testForEachPlantOrder();
    testForEachPlantEmpty();
    testForEachPlantChangesPlants();
    return tests::result();
}
