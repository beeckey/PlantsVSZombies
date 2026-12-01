#include "gui/views/ZombieView.h"

namespace gui {

ZombieView::ZombieView(const TextureAtlas& atlas, logic::Vec2 position, int lane, logic::ZombieType type) : EntityView(atlas, position, lane),
    type{type}{
    play(clipFor("Walking"));
}

void ZombieView::animate(float dt) {
    EntityView::animate(dt);                         // first what the base does (the time)
    if (isDying and animation.isDone()) { finish(); }  // death animation over -> the view can go
}

void ZombieView::onModelEvent(const logic::Event& event) {
    if (event.type == logic::EventType::StateChanged) {
        if (event.identifier == "Dying"){isDying = true;}
        if (event.identifier == "Vaulting"){hasVaulted = true;}
        play(clipFor(event.identifier));
    }

    if (event.type == logic::EventType::Died and !isDying) {
        isDying = true;                     // killed without a last update (a mower): fall over anyway
        play(clipFor("Dying"));
    }
}

sf::Vector2f ZombieView::anchor(const Camera& camera) const {
    const sf::Vector2f pixel = camera.toPixel(position);
    return {pixel.x - 45.0f, pixel.y + 30.0f};
}

int ZombieView::getLayer() const {
    return 2;
}

std::string ZombieView::clipFor(std::string_view state) const {
    std::string folder;
    switch (type) {
        case logic::ZombieType::Basic:        folder = "zombie_basic"; break;
        case logic::ZombieType::Conehead:     folder = "zombie_cone"; break;
        case logic::ZombieType::Buckethead:     folder = "zombie_bucket"; break;
        case logic::ZombieType::PoleVaulting:     folder = "zombie_polevaulter"; break;
        case logic::ZombieType::Newspaper:     folder = "zombie_newspaper"; break;
    }
    if (state == "Eating")   { return folder + "/eat"; }
    if (state == "Vaulting") { return folder + "/jump"; }
    if (state == "Dying") {
        // cone and bucket have no death animation (the hat is gone by then): the basic one
        if (type == logic::ZombieType::Conehead or type == logic::ZombieType::Buckethead) { return "zombie_basic/death"; }
        return folder + "/death";
    }
    // Walking: the Pole Vaulter runs with its pole until it has vaulted
    if (type == logic::ZombieType::PoleVaulting and !hasVaulted) { return folder + "/run"; }
    return folder + "/walk";
}

} // namespace gui
