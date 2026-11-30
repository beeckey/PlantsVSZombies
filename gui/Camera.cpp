#include "gui/Camera.h"

namespace gui {

Camera::Camera(sf::FloatRect lawnArea) : lawnArea{lawnArea}{
}

sf::Vector2f Camera::toPixel(logic::Vec2 world) const {
    sf::Vector2f pixel;
    pixel.x = lawnArea.position.x + (world.x + 1.0f) / 2.0f * lawnArea.size.x;
    pixel.y = lawnArea.position.y + (world.y + 1.0f) / 2.0f * lawnArea.size.y;
    return pixel;
}

logic::Vec2 Camera::toWorld(sf::Vector2f pixel) const {
    logic::Vec2 world;
    world.x = (pixel.x - lawnArea.position.x) / lawnArea.size.x * 2.0f - 1.0f;
    world.y = (pixel.y - lawnArea.position.y) / lawnArea.size.y * 2.0f - 1.0f;
    return world;
}

sf::Vector2f Camera::pixelsPerWorldUnit() const {
    return {lawnArea.size.x / 2.0f, lawnArea.size.y / 2.0f};
}

void Camera::setLawnArea(sf::FloatRect lawnArea) {
    this -> lawnArea = lawnArea; //this cause member and argument have same name
}

} // namespace gui
