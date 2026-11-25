#ifndef PVZ_LOGIC_MODEL_SUN_H
#define PVZ_LOGIC_MODEL_SUN_H

#include "logic/model/EntityModel.h"
#include "logic/config/Stats.h"

namespace logic {

// A sun: made by the World (through the factory), from the sky or by a Sunflower.
// It falls straight down until it reaches landingY (a Sunflower's sun starts there, so it lies still at once).
// Its lifetime only counts while it lies still; when it runs out, the sun is gone.
// It can be collected at any time, also while falling.
class Sun : public EntityModel {
public:
    // id: given by the World (one counter for sky and Sunflower sun, from 0).
    // landingY: where it stops falling (the World picks a random row for sky sun).
    Sun(int id, Vec2 position, float width, float height, float landingY, const SunStats& stats);

    void update(WorldContext& context) override;

    // Collected by the Player: sends SunCollected (value = how much sun), then the sun is gone.
    // The World adds getValue() to the sun counter; a sun that is already gone can't be collected.
    void collect();

    [[nodiscard]] int getId() const;
    [[nodiscard]] int getValue() const;
    [[nodiscard]] bool isLanded() const;

protected:
    // EntityModel's event (type, x, y) + identifier "Sun" and entityId (the sun's id).
    [[nodiscard]] Event makeEvent(EventType eventType) const override;

private:
    // The only place where a sun disappears: collected or expired. Sends Died, only once.
    void kill();
    int id = 0;
    int value = 0;
    float fallSpeed = 0.0f;
    float landingY = 0.0f;
    int ticksUntilDead = 0;

};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_SUN_H
