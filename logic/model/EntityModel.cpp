#include "logic/model/EntityModel.h"

namespace logic {
    EntityModel::EntityModel(Vec2 position, float width, float height) : position{position},
        width{width},
        height{height}
    {}

EntityModel::~EntityModel() = default;

Rect EntityModel::getHitbox() const {
    Rect hitbox;
    //move center position to top left
    hitbox.topLeft.x = position.x - width / 2.0f;
    hitbox.topLeft.y = position.y - height / 2.0f;
    hitbox.width = width;
    hitbox.height = height;

    return hitbox;
}

Vec2 EntityModel::getPosition() const {
    return position;
}

bool EntityModel::isDead() const {
    return dead;
}

Event EntityModel::makeEvent(EventType eventType) const {
    Event event;
    event.type = eventType;
    event.x = position.x; event.y = position.y;
    return event;

}

} // namespace logic
