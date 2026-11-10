#include "logic/model/Zombie.h"

namespace logic {

Zombie::Zombie(Vec2 position, float width, float height, int lane, const ZombieStats& stats) : EntityModel(position, width, height),
    speed(stats.speed), health(stats.health), armour(stats.armour),
    biteDamage(stats.biteDamage), lane(lane), biteInterval(stats.biteInterval){
}

void Zombie::update(WorldContext& context) {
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
    if (health <= 0){dead = true;}
}

void Zombie::kill(DeathCause cause) {
    dead = true;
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
}// namespace logic
