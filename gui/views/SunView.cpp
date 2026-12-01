#include "gui/views/SunView.h"

namespace gui {

SunView::SunView(const TextureAtlas& atlas, logic::Vec2 position) : EntityView(atlas, position, logic::ROWS){
    play("sun/idle");
}

void SunView::onModelEvent(const logic::Event& event) {
    if (event.type == logic::EventType::Died) { finish(); }
}

sf::Vector2f SunView::anchor(const Camera& camera) const {
    return camera.toPixel(position);
}

int SunView::getLayer() const {
    return 0;
}

} // namespace gui
