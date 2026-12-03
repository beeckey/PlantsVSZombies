#include "gui/views/PlantView.h"

namespace gui {

PlantView::PlantView(const TextureAtlas& atlas, logic::Vec2 position, logic::Cell cell, logic::PlantType type, int maxHealth)
    : EntityView(atlas, position, cell.row), type{type}, maxHealth{maxHealth}, healthLeft{maxHealth}{
    if (type == logic::PlantType::CherryBomb) { play(clip("fuse")); }
    else if (type == logic::PlantType::PotatoMine) { play(clip("unarmed")); }
    else { play(clip(idleName())); }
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

    if (exploding) {
        explosionTimeLeft -= dt;
        if (explosionTimeLeft <= 0.0f) { finish(); }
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
    if (event.type == logic::EventType::Died and !exploding) { finish(); }   // an exploding plant finishes after its explosion

    if (event.type == logic::EventType::Damaged) {
        const std::string before = idleName();
        healthLeft = event.value;                          // Damaged carries the health left
        if (idleName() != before) { play(clip(idleName())); }   // more cracked: the other animation
    }
    if (event.type == logic::EventType::Exploded) {
        exploding = true;
        explosionTimeLeft = EXPLOSION_SECONDS;
        play(type == logic::PlantType::CherryBomb ? "effects/explosion_powie" : "effects/explosion_spudow");
    }
}

sf::Vector2f PlantView::anchor(const Camera& camera) const {
    const sf::Vector2f pixel = camera.toPixel(position);
    if (exploding) { return {pixel.x - 100.0f, pixel.y - 100.0f}; }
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

std::string PlantView::idleName() const {
    if (type != logic::PlantType::WallNut) { return "idle"; }
    if (healthLeft * 3 <= maxHealth) { return "idle_cracked2"; }
    if (healthLeft * 3 <= maxHealth * 2) { return "idle_cracked1"; }
    return "idle";
}

} // namespace gui
