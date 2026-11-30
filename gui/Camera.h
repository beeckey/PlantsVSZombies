#ifndef PVZ_GUI_CAMERA_H
#define PVZ_GUI_CAMERA_H

#include "logic/core/Types.h"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

namespace gui {

// Projects the world (the lawn, -1..1 on both axes, y down) onto the pixels of the window, and back.
// The logic never knows about pixels; the views ask the Camera where to draw, and the input asks it which
// world position a mouse click is (the inverse projection). Done by hand, without SFML's view utilities.
// The lawn is drawn in one rectangle of the window (lawnArea); the HUD is outside it.
class Camera {
public:
    // lawnArea: where the lawn is drawn, in pixels. For an 800x600 window: left 40, top 80, 720 x 500
    // (9 columns of 80 px, 5 rows of 100 px, as in the sprite pack).
    explicit Camera(sf::FloatRect lawnArea);

    // A world position -> the pixel it is drawn at. (-1, -1) is the top-left corner of the lawn area.
    [[nodiscard]] sf::Vector2f toPixel(logic::Vec2 world) const;
    // A pixel (a mouse click) -> the world position. The exact inverse of toPixel.
    [[nodiscard]] logic::Vec2 toWorld(sf::Vector2f pixel) const;
    // How many pixels one world unit is, horizontally and vertically (for sizes, not positions).
    [[nodiscard]] sf::Vector2f pixelsPerWorldUnit() const;

    // When the window changes size: the lawn is drawn in another rectangle.
    void setLawnArea(sf::FloatRect lawnArea);

private:
    sf::FloatRect lawnArea;
};

} // namespace gui

#endif // PVZ_GUI_CAMERA_H
