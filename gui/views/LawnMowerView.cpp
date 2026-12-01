#include "gui/views/LawnMowerView.h"

namespace gui {

LawnMowerView::LawnMowerView(const TextureAtlas& atlas, logic::Vec2 position, int lane) : EntityView(atlas, position, lane){
    play("lawnmower/idle");
}

void LawnMowerView::onModelEvent(const logic::Event& event) {
    if (event.type == logic::EventType::Died) { finish(); }
}

sf::Vector2f LawnMowerView::anchor(const Camera& camera) const {
    const sf::Vector2f pixel = camera.toPixel(position);
    return {pixel.x - 36.0f, pixel.y + 30.0f};
}

int LawnMowerView::getLayer() const {
    return 0;
}

} // namespace gui
