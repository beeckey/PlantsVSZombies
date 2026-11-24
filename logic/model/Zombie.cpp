#include "logic/model/Zombie.h"
#include "logic/model/zombie_states/ZombieState.h"
#include "logic/model/zombie_states/WalkingState.h"
#include "logic/model/zombie_states/DyingState.h"
#include "logic/model/zombie_states/EatingState.h"

namespace logic {

Zombie::Zombie(ZombieType type, Vec2 position, float width, float height, int lane, const ZombieStats& stats) : EntityModel(position, width, height),
    speed(stats.speed), health(stats.health), armour(stats.armour),
    biteDamage(stats.biteDamage), lane(lane), biteInterval(stats.biteInterval), type(type),
    state(std::make_unique<WalkingState>())
    {
}

Zombie::~Zombie() = default;

void Zombie::update(WorldContext& context) {
    if (dead and state->getName() != "Dying") {
        state = std::make_unique<DyingState>();
    }
    std::unique_ptr<ZombieState> next = state->update(*this, context);
    if (next) {
        state = std::move(next);
    }
    if (dead and state->getName() != "Dying") {
        state = std::make_unique<DyingState>();
    }

    if (slowTicksLeft) {
        slowTicksLeft -= 1;
    }
}

void Zombie::move() {
    if (slowTicksLeft) {
        position.x -= (speed * slowFactor);
    }
    else {
        position.x -= speed;
    }
}

void Zombie::move(float distance) { //only called when vaulting to avoid 'slow jump'
    position.x -= distance;
}

void Zombie::takeDamage(int damage) {
    if (armour == 0) {health -= damage;}
    else if (armour > damage){armour -= damage;}
    else if (armour == damage){armour = 0; onArmourLost();}
    else if (armour < damage) {
        damage -= armour;
        armour = 0;
        health -= damage;
        onArmourLost();
    }
    if (health <= 0){kill(DeathCause::Plant);}
}

void Zombie::kill(DeathCause cause) {
    dead = true;
}

void Zombie::applySlow(float factor, int ticks) {
    slowTicksLeft = ticks;
    slowFactor = factor;
}

std::unique_ptr<ZombieState> Zombie::onReachPlant() {
    return std::make_unique<EatingState>();
}

int Zombie::getBiteInterval() const {
    if (slowTicksLeft) {
        return static_cast<int>(std::lround(biteInterval / slowFactor));
    }
    return biteInterval;
}

int Zombie::getBiteDamage() const {
    return biteDamage;
}

void Zombie::onArmourLost() {
}

ZombieType Zombie::getType() const {
    return type;
}

int Zombie::getLane() const {
    return lane;
}

std::string_view Zombie::getStateName() const {
    return state -> getName();
}
}// namespace logic
