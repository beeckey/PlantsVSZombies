#include "gui/Camera.h"
#include "logic/core/Types.h"
#include "logic/world/Lawn.h"
#include "tests/TestHelpers.h"

#include <cmath>
#include <string>

using gui::Camera;
using logic::Vec2;
using tests::almostEqual;
using tests::check;

namespace {

// The lawn of an 800x600 window, as in the sprite pack: left 40, top 80, 9 x 80 px wide, 5 x 100 px high.
Camera makeCamera() {
    return Camera{sf::FloatRect{{40.0f, 80.0f}, {720.0f, 500.0f}}};
}

bool samePixel(sf::Vector2f a, sf::Vector2f b) {
    return almostEqual(a.x, b.x, 0.01f) && almostEqual(a.y, b.y, 0.01f);
}

std::string show(sf::Vector2f pixel) {
    return "(" + std::to_string(pixel.x) + ", " + std::to_string(pixel.y) + ")";
}

// WORLD -> PIXEL ===================================================================================

void testCorners() {
    const Camera camera = makeCamera();
    check(samePixel(camera.toPixel(Vec2{-1.0f, -1.0f}), {40.0f, 80.0f}),
          "(-1, -1) is the top-left corner of the lawn (got " + show(camera.toPixel(Vec2{-1.0f, -1.0f})) + ")");
    check(samePixel(camera.toPixel(Vec2{1.0f, 1.0f}), {760.0f, 580.0f}), "(1, 1) is the bottom-right corner");
    check(samePixel(camera.toPixel(Vec2{0.0f, 0.0f}), {400.0f, 330.0f}), "(0, 0) is the middle of the lawn");
}

// Every cell's top-left corner lands where the sprite pack says: (40 + 80 * column, 80 + 100 * row).
void testCells() {
    const Camera camera = makeCamera();
    bool all = true;
    for (int row = 0; row < logic::ROWS; ++row) {
        for (int column = 0; column < logic::COLUMNS; ++column) {
            const Vec2 centre = logic::Lawn::cellToWorld(logic::Cell{row, column});
            const Vec2 topLeft{centre.x - logic::CELL_WIDTH / 2.0f, centre.y - logic::CELL_HEIGHT / 2.0f};
            const sf::Vector2f expected{40.0f + 80.0f * static_cast<float>(column), 80.0f + 100.0f * static_cast<float>(row)};
            all = all && samePixel(camera.toPixel(topLeft), expected);
        }
    }
    check(all, "every cell is 80 x 100 px, at (40 + 80 * column, 80 + 100 * row)");
}

// Outside the lawn too (a zombie waiting right of it, a mower left of it): no clamping.
void testOutsideTheLawn() {
    const Camera camera = makeCamera();
    check(camera.toPixel(Vec2{1.2f, 0.0f}).x > 760.0f, "right of the lawn: right of pixel 760");
    check(camera.toPixel(Vec2{-1.1f, 0.0f}).x < 40.0f, "left of the lawn: left of pixel 40");
}

// PIXEL -> WORLD ===================================================================================

void testInverse() {
    const Camera camera = makeCamera();
    const Vec2 middle = camera.toWorld({400.0f, 330.0f});
    check(almostEqual(middle.x, 0.0f) && almostEqual(middle.y, 0.0f), "pixel (400, 330) is world (0, 0)");
    const Vec2 corner = camera.toWorld({40.0f, 80.0f});
    check(almostEqual(corner.x, -1.0f) && almostEqual(corner.y, -1.0f), "pixel (40, 80) is world (-1, -1)");

    bool roundTrip = true;
    for (float x = -1.3f; x <= 1.3f; x += 0.1f) {
        for (float y = -1.2f; y <= 1.2f; y += 0.1f) {
            const Vec2 back = camera.toWorld(camera.toPixel(Vec2{x, y}));
            roundTrip = roundTrip && almostEqual(back.x, x, 0.0001f) && almostEqual(back.y, y, 0.0001f);
        }
    }
    check(roundTrip, "toWorld(toPixel(p)) == p, also outside the lawn");
}

// A click is in the right cell: the middle of cell (3, 7) on the screen is cell (3, 7) in the logic.
void testClickToCell() {
    const Camera camera = makeCamera();
    const sf::Vector2f click{40.0f + 80.0f * 7.0f + 40.0f, 80.0f + 100.0f * 3.0f + 50.0f};
    const std::optional<logic::Cell> cell = logic::Lawn::worldToCell(camera.toWorld(click));
    check(cell.has_value() && cell->row == 3 && cell->column == 7, "a click in the middle of cell (3, 7) is cell (3, 7)");
    check(!logic::Lawn::worldToCell(camera.toWorld({400.0f, 40.0f})).has_value(), "a click in the HUD is no cell");
}

// SIZES AND RESIZING ===============================================================================

void testPixelsPerWorldUnit() {
    const Camera camera = makeCamera();
    const sf::Vector2f scale = camera.pixelsPerWorldUnit();
    check(almostEqual(scale.x, 360.0f) && almostEqual(scale.y, 250.0f), "720 x 500 px for 2 x 2 units: 360 x 250 per unit");
    check(almostEqual(logic::CELL_WIDTH * scale.x, 80.0f) && almostEqual(logic::CELL_HEIGHT * scale.y, 100.0f),
          "a cell is 80 x 100 px");
}

void testSetLawnArea() {
    Camera camera = makeCamera();
    camera.setLawnArea(sf::FloatRect{{80.0f, 160.0f}, {1440.0f, 1000.0f}}); // twice as big
    check(samePixel(camera.toPixel(Vec2{-1.0f, -1.0f}), {80.0f, 160.0f}), "after a resize: the new corner");
    check(almostEqual(camera.pixelsPerWorldUnit().x, 720.0f), "and the new scale");
}

} // namespace

int main() {
    testCorners();
    testCells();
    testOutsideTheLawn();
    testInverse();
    testClickToCell();
    testPixelsPerWorldUnit();
    testSetLawnArea();
    return tests::result();
}
