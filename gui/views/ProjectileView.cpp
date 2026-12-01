#include "gui/views/ProjectileView.h"

namespace gui {

ProjectileView::ProjectileView(const TextureAtlas& atlas, logic::Vec2 position, int lane, logic::ProjectileType type) : EntityView(atlas, position, lane){
    play(clipFor(type));
}

void ProjectileView::onModelEvent(const logic::Event& event) {
    if (event.type == logic::EventType::StateChanged) {
        if (event.identifier == "Fire")        { play(clipFor(logic::ProjectileType::Fire)); }
        else if (event.identifier == "Frozen") { play(clipFor(logic::ProjectileType::Frozen)); }
        else                                   { play(clipFor(logic::ProjectileType::Normal)); }
    }
    if (event.type == logic::EventType::Died) { finish(); }
}

sf::Vector2f ProjectileView::anchor(const Camera& camera) const {
    const sf::Vector2f pixel = camera.toPixel(position);
    return {pixel.x, pixel.y - 20.0f};
}

int ProjectileView::getLayer() const {
    return 3;
}

std::string_view ProjectileView::clipFor(logic::ProjectileType type) {
    switch (type) {
        case logic::ProjectileType::Normal: return "projectile/pea";
        case logic::ProjectileType::Frozen: return "projecitle/snowpea";
        case logic::ProjectileType::Fire:   return "projectile/firepea";
    }
    return "projectile/pea";
}

} // namespace gui
