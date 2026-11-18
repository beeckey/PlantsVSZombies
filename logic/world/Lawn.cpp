#include "logic/world/Lawn.h"
#include <cmath>

namespace logic {

bool Lawn::isInside(Cell cell) {
    return cell.row >= 0 and cell.row < ROWS and cell.column >= 0 and cell.column < COLUMNS;
}

Vec2 Lawn::cellToWorld(Cell cell) {
    const float x = -1.0f + cell.column * CELL_WIDTH + CELL_WIDTH / 2.0f;
    const float y = -1.0f + cell.row * CELL_HEIGHT + CELL_HEIGHT / 2.0f;
    return Vec2{x, y};
}

std::optional<Cell> Lawn::worldToCell(Vec2 position) {
    //narrowing conversion, but that's kinda the point lol
    const int column = static_cast<int>(std::floor((position.x + 1.0f) / CELL_WIDTH));
    const int row = static_cast<int>(std::floor((position.y + 1.0f) / CELL_HEIGHT));
    const Cell cell{row, column};
    if (!isInside(cell)) {
        return std::nullopt;
    }
    return cell;
}

Plant* Lawn::plantAt(Cell cell) const {
    if (!isInside(cell)) {
        return nullptr;
    }
    return grid[cell.row][cell.column].get(); //basically "observer pointer"
}

void Lawn::place(Cell cell, std::unique_ptr<Plant>&& plant) {
    if (!isInside(cell)) {
        return;
    }
    grid[cell.row][cell.column] = std::move(plant);
}

void Lawn::remove(Cell cell) {
    if (!isInside(cell)) {
        return;
    }
    grid[cell.row][cell.column].reset(); //reset cleares unique pointer & removes the plant in doing so
}

void Lawn::forEachPlant(const std::function<void(Plant&)>& action) { //runs a given function on each plant
    for (auto& row : grid) {
        for (auto& plant : row) {
            if (plant) {
                action(*plant);
            }
        }
    }
}

} // namespace logic
