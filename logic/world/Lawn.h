#ifndef PVZ_LOGIC_WORLD_LAWN_H
#define PVZ_LOGIC_WORLD_LAWN_H

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include "logic/core/Types.h"
#include "logic/model/Plant.h"

namespace logic {

// The 5x9 grid of plants. The Lawn owns the plants; an empty cell has no plant.
class Lawn {
public:
    // True if the cell lies on the lawn (row 0..ROWS-1, column 0..COLUMNS-1).
    [[nodiscard]] static bool isInside(Cell cell);

    // Centre of a cell in world coordinates (-1..1 on both axes).
    [[nodiscard]] static Vec2 cellToWorld(Cell cell);
    // The cell a world position lies in, or nullopt if it is outside the lawn.
    [[nodiscard]] static std::optional<Cell> worldToCell(Vec2 position);

    // The plant in a cell, or nullptr if the cell is empty. The Lawn stays the owner.
    [[nodiscard]] Plant* plantAt(Cell cell) const;
    // Puts a plant in a cell; the Lawn takes ownership.
    void place(Cell cell, std::unique_ptr<Plant>&& plant);
    // Removes (and destroys) the plant in a cell.
    void remove(Cell cell);

    // Calls action for every plant, row by row and left to right.
    void forEachPlant(const std::function<void(Plant&)>& action);

private:
    std::array<std::array<std::unique_ptr<Plant>, COLUMNS>, ROWS> grid;
};

} // namespace logic

#endif // PVZ_LOGIC_WORLD_LAWN_H
