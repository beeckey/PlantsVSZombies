#include "logic/model/Sun.h"

namespace logic {

Sun::Sun(int id, Vec2 position, float width, float height, float landingY, const SunStats& stats)
    : EntityModel(position, width, height), id(id), value(stats.value), fallSpeed(stats.fallSpeed),
    landingY(landingY), ticksUntilDead(stats.lifetime){
}

void Sun::update(WorldContext& context) {
    if (isDead()){return;}
    if (!isLanded()) {
        position.y += fallSpeed; // grows downward;
        if (position.y >= landingY) {
            position.y = landingY;
        }
        notifyObservers(makeEvent(EventType::Moved));
    }
    else {
        ticksUntilDead --;
        if (ticksUntilDead <= 0) {
            kill();
        }
    }
}

void Sun::collect() {
    if (isDead()){return;}
    Event event = makeEvent(EventType::SunCollected);
    event.value = value;
    notifyObservers(event);
    kill();
}

int Sun::getId() const {
    return id;
}

int Sun::getValue() const {
    return value;
}

bool Sun::isLanded() const {
    return position.y == landingY;
}

void Sun::kill() {
    if (isDead()){return;}
    dead = true;
    notifyObservers(makeEvent(EventType::Died));
}

Event Sun::makeEvent(EventType eventType) const {
    Event event = EntityModel::makeEvent(eventType);
    event.identifier = "Sun";
    event.entityId = id;
    return event;
}

} // namespace logic
