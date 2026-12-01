#include "gui/views/PlantView.h"

namespace gui {

PlantView::PlantView(const TextureAtlas& atlas, logic::Vec2 position, logic::Cell cell, logic::PlantType type)
    : EntityView(atlas, position, cell.row), type{type}{
    if (type == logic::PlantType::CherryBomb) { play(clip("fuse")); }
    else if (type == logic::PlantType::PotatoMine) { play(clip("unarmed")); }
    else { play(clip("idle")); }
}

void PlantView::animate(float dt) {
    EntityView::animate(dt);
    if (shooting and animation.hasPlayedOnce()) {
        shooting = false;
        play(clip("idle"));
    }
    if (arming and animation.isDone()) {         // "arming" is no loop: isDone works
        arming = false;
        play(clip("armed"));
    }
}

void PlantView::onModelEvent(const logic::Event& event) {
    if (event.type == logic::EventType::Shot) {
        shooting = true;
        play(clip("shoot"));                     // from the start, for every pea
    }
    if (event.type == logic::EventType::StateChanged and event.identifier == "Armed") {
        arming = true;
        play(clip("arming"));
    }
    if (event.type == logic::EventType::Died) { finish(); }
}

sf::Vector2f PlantView::anchor(const Camera& camera) const {
    const sf::Vector2f pixel = camera.toPixel(position);
    return {pixel.x - 40.0f, pixel.y - 50.0f};
}

int PlantView::getLayer() const {
    return 1;
}

std::string PlantView::clip(std::string_view animationName) const {
    std::string folder{logic::plantName(type)};        // "Peashooter"
    for (char& letter : folder) {
        letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));   // "peashooter"
    }
    return folder + "/" + std::string{animationName};  // "peashooter/shoot"
}

} // namespace gui
