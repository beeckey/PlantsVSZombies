#include "logic/model/Zombie.h"

namespace logic {

Zombie::Zombie(Vec2 position, float width, float height) : EntityModel(position, width, height) {
}

void Zombie::update(WorldContext& context) {
}

void Zombie::takeDamage(int damage) {
}

void Zombie::kill(DeathCause cause) {
}

void Zombie::applySlow(float factor, int ticks) {
}

void Zombie::onReachPlant() {
}

int Zombie::getBiteDamage() const {
}

void Zombie::onArmourLost() {
}

} // namespace logic
