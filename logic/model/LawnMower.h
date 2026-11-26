#ifndef PVZ_LOGIC_MODEL_LAWNMOWER_H
#define PVZ_LOGIC_MODEL_LAWNMOWER_H

#include "logic/model/EntityModel.h"
#include "logic/config/Stats.h"

namespace logic {

// One lawn mower per lane, waiting on the left of the lawn. The World triggers it when a zombie's
// centre reaches the left side of its lane (x <= -1). Then it drives to the right with its speed,
// kills every zombie in its lane it touches (DeathCause::LawnMower: no reward), and is gone
// once it has left the lawn on the right. It can only be used once per level.
class LawnMower : public EntityModel {
public:
    LawnMower(Vec2 position, float width, float height, int lane, const LawnMowerStats& stats);

    void update(WorldContext& context) override;

    // Starts the mower: sends MowerTriggered (for the Score and the trace). Only works once.
    void trigger();

    [[nodiscard]] bool isTriggered() const;
    [[nodiscard]] int getLane() const;

protected:
    // EntityModel's event (type, x, y) + identifier "LawnMower" and lane.
    [[nodiscard]] Event makeEvent(EventType eventType) const override;

private:
    // The only place where a mower disappears: it left the lawn. Sends Died, only once.
    void kill();
    int lane = 0;
    float speed = 0.0f;
    bool triggered = false;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_LAWNMOWER_H
