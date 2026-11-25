#ifndef PVZ_LOGIC_MODEL_ZOMBIE_H
#define PVZ_LOGIC_MODEL_ZOMBIE_H

#include <memory>
#include <string_view>
#include "logic/model/EntityModel.h"
#include "logic/config/Stats.h"

namespace logic {

class WorldContext;
class ZombieState;


class Zombie : public EntityModel {
public:
    // type: which zombie this is (Basic, Conehead, ...), for the events (Score, trace, views).
    Zombie(ZombieType type, Vec2 position, float width, float height, int lane, const ZombieStats& stats);
    ~Zombie() override;

    void update(WorldContext& context) override;

    void move();
    // Moves the zombie a given distance to the left, without speed or slow (used by VaultingState).
    void move(float distance);
    [[nodiscard]] std::string_view getStateName() const;

    void takeDamage(int damage);
    void kill(DeathCause cause);
    void applySlow(float factor, int ticks);
    // Called when the zombie touches a plant; returns the state to switch to.
    // A normal zombie starts eating; the Pole Vaulter overrides this to vault.
    virtual std::unique_ptr<ZombieState> onReachPlant();
    [[nodiscard]] int getBiteDamage() const;
    // Ticks between two bites, slow included (divided by the slow factor).
    [[nodiscard]] int getBiteInterval() const;
    [[nodiscard]] int getLane() const;
    [[nodiscard]] ZombieType getType() const;

protected:
    virtual void onArmourLost();
    // EntityModel's event (type, x, y) + identifier (zombieName(type)) and lane.
    [[nodiscard]] Event makeEvent(EventType eventType) const override;
    float speed = 0.0f;
    int health = 0;
    int armour = 0;
    int biteDamage = 0;
    int slowTicksLeft = 0;
    float slowFactor = 1.0f;
    int lane = 0;
    int biteInterval = 0; //amount of ticks between 2 bites

private:
    ZombieType type = ZombieType::Basic;
    std::unique_ptr<ZombieState> state;
};

} // namespace logic

#endif // PVZ_LOGIC_MODEL_ZOMBIE_H
