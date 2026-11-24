#include "logic/model/Plant.h"

namespace logic {

Plant::Plant(PlantType type, Vec2 position, float width, float height, Cell cell, const PlantStats& stats) : EntityModel(position, width, height),
    cell(cell), health(stats.health), type(type)
    {}

void Plant::takeDamage(int damage) {
    health -= damage;
    if (health <= 0){dead = true;}
}

PlantType Plant::getType() const {
    return type;
}

Cell Plant::getCell() const {
    return cell;
}

void Plant::onZombieContact(WorldContext& context) {
}

void Plant::onPeaPass(Projectile& projectile) {
}

} // namespace logic
