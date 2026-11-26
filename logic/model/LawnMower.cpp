#include "logic/model/LawnMower.h"
#include "logic/model/Zombie.h"
#include "logic/world/WorldContext.h"

namespace logic {

LawnMower::LawnMower(Vec2 position, float width, float height, int lane, const LawnMowerStats& stats)
    : EntityModel(position, width, height), lane(lane), speed(stats.speed){
}

void LawnMower::update(WorldContext& context) {
    if (isDead() or !triggered){return;}
    position.x += speed;
    notifyObservers(makeEvent(EventType::Moved));
    if (getHitbox().left() > 1.0f){kill(); return;}
    for (Zombie* zombie : context.zombiesHitBy(*this)) {
        zombie -> kill(DeathCause::LawnMower);
    }
}

void LawnMower::trigger() {
    if (triggered or isDead()) {return;}
    triggered = true;
    notifyObservers(makeEvent(EventType::MowerTriggered));
}

bool LawnMower::isTriggered() const {
    return triggered;
}

int LawnMower::getLane() const {
    return lane;
}

void LawnMower::kill() {
    if (isDead()){return;}
    dead = true;
    notifyObservers(makeEvent(EventType::Died));
}

Event LawnMower::makeEvent(EventType eventType) const {
    Event event = EntityModel::makeEvent(eventType);
    event.identifier = "LawnMower";
    event.lane = lane;
    return event;
}

} // namespace logic
