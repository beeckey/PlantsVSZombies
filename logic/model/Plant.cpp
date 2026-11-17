#include "logic/model/Plant.h"

namespace logic {

Plant::Plant(Vec2 position, float width, float height, Cell cell, const PlantStats& stats) : EntityModel(position, width, height),
    cell(cell), health(stats.health)
    {}

void Plant::takeDamage(int damage) {
    health -= damage;
    if (health <= 0){dead = true;}
}

Cell Plant::getCell() const {
    return cell;
}

void Plant::onZombieContact(WorldContext& context) {
}

void Plant::onPeaPass(Projectile& projectile) {
}

} // namespace logic
