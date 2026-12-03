#include "gui/views/ZombieView.h"

namespace gui {

ZombieView::ZombieView(const TextureAtlas& atlas, logic::Vec2 position, int lane, logic::ZombieType type, int maxArmour) : EntityView(atlas, position, lane),
    type{type}, maxArmour{maxArmour}, armourLeft{maxArmour}{
    play(clipFor("Walking"));
}

void ZombieView::animate(float dt) {
    EntityView::animate(dt);                         // first what the base does (the time)
    if (isDying and animation.isDone()) { finish(); }  // death animation over -> the view can go

    if (gasping and animation.isDone()) {
        gasping = false;
        play(clipFor(state));                            // now walk_angry / eat_angry
    }

}

void ZombieView::onModelEvent(const logic::Event& event) {
    if (event.type == logic::EventType::Died and !isDying) {
        isDying = true;                     // killed without a last update (a mower): fall over anyway
        play(clipFor("Dying"));
    }

    if (event.type == logic::EventType::StateChanged) {
        state = std::string{event.identifier};
        if (state == "Dying")    { isDying = true; gasping = false; }  
        if (state == "Vaulting") { hasVaulted = true; vaultStartX = position.x; }
        if (!gasping) { play(clipFor(state)); }          // during the gasp: first finish it
    }
    if (event.type == logic::EventType::Damaged) {
        const int before = damageStage();
        armourLeft = event.armour;
        if (damageStage() != before and !gasping) { play(clipFor(state)); }   // more dented: the other animation
    }
    if (event.type == logic::EventType::ArmourLost) {
        armourLost = true;
        if (type == logic::ZombieType::Newspaper) {
            gasping = true;
            play("zombie_newspaper/gasp");               // shocked: the paper is gone
        } else {
            play(clipFor(state));                        // the hat is gone
        }
    }

}

sf::Vector2f ZombieView::anchor(const Camera& camera) const {
    const logic::Vec2 drawn = (state == "Vaulting") ? logic::Vec2{vaultStartX, position.y} : position;
    const sf::Vector2f pixel = camera.toPixel(drawn);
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
    if (state == "Vaulting") { return folder + "/jump"; }
    if (state == "Dying") {
        // cone and bucket have no death animation (the hat is gone by then): the basic one
        if (type == logic::ZombieType::Conehead or type == logic::ZombieType::Buckethead) { return "zombie_basic/death"; }
        return folder + "/death";
    }
    // Walking: the Pole Vaulter runs with its pole until it has vaulted
    if (type == logic::ZombieType::PoleVaulting and !hasVaulted) { return folder + "/run"; }

    // without its hat a cone or bucket zombie is a basic zombie
    if (armourLost and (type == logic::ZombieType::Conehead or type == logic::ZombieType::Buckethead)) {
        folder = "zombie_basic";
    }
    // the animation name: "walk" or "eat"
    std::string animation = (state == "Eating") ? "eat" : "walk";
    if (armourLost and type == logic::ZombieType::Newspaper) { animation += "_angry"; }        // walk_angry
    else if (!armourLost and damageStage() > 0) { animation += "_damaged" + std::to_string(damageStage()); }   // walk_damaged1
    return folder + "/" + animation;
}

int ZombieView::damageStage() const {
    if (maxArmour == 0 or armourLeft <= 0) { return 0; }
    if (armourLeft * 3 <= maxArmour) { return 2; }        // a third or less left: badly dented, / would round down
    if (armourLeft * 3 <= maxArmour * 2) { return 1; }    // two thirds or less: dented, / would round down
    return 0;
}

} // namespace gui
