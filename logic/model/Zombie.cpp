#include "logic/model/Zombie.h"
#include "logic/model/zombie_states/ZombieState.h"
#include "logic/model/zombie_states/WalkingState.h"
#include "logic/model/zombie_states/DyingState.h"

namespace logic {

Zombie::Zombie(Vec2 position, float width, float height, int lane, const ZombieStats& stats) : EntityModel(position, width, height),
    speed(stats.speed), health(stats.health), armour(stats.armour),
    biteDamage(stats.biteDamage), lane(lane), biteInterval(stats.biteInterval),
    state(std::make_unique<WalkingState>())
    {
}

Zombie::~Zombie() = default;

void Zombie::update(WorldContext& context) {
    std::unique_ptr<ZombieState> next = state->update(*this, context);
    if (next) {
        state = std::move(next);
    }
}

void Zombie::move() {
    if (slowTicksLeft > 0) {
        position.x -= (speed * slowFactor);
        slowTicksLeft -= 1;
    }
    else {
        position.x -= speed;
    }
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
    state = std::make_unique<DyingState>(); //switch to DyingState (cause dead)
}

void Zombie::applySlow(float factor, int ticks) {
    slowTicksLeft = ticks;
    slowFactor = factor;
}

void Zombie::onReachPlant() {
}

int Zombie::getBiteDamage() const {
    return biteDamage;
}

void Zombie::onArmourLost() {
}

int Zombie::getLane() const {
    return lane;
}

std::string_view Zombie::getStateName() const {
    return state -> getName();
}
}// namespace logic
