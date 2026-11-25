#ifndef PVZ_LOGIC_MODEL_ENTITYMODEL_H
#define PVZ_LOGIC_MODEL_ENTITYMODEL_H

#include "logic/core/Event.h"
#include "logic/core/Subject.h"
#include "logic/core/Types.h"

namespace logic {

class WorldContext;


class EntityModel : public Subject {
public:
    virtual ~EntityModel();

    virtual void update(WorldContext& context) = 0;

    [[nodiscard]] Rect getHitbox() const;
    [[nodiscard]] Vec2 getPosition() const;
    [[nodiscard]] bool isDead() const;

protected: //only subclasses should make an EntityModel
    Vec2 position;
    float width = 0.0f;
    float height = 0.0f;
    bool dead = false;
    EntityModel(Vec2 position, float width, float height);

    // An event with what every entity knows: the event type and its position (x, y).
    // Subclasses override it to add what only they know (identifier, lane), so every
    // notifyObservers starts from makeEvent(...) and only fills in the extra fields.
    [[nodiscard]] virtual Event makeEvent(EventType eventType) const;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_ENTITYMODEL_H
