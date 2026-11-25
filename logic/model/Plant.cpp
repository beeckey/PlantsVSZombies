#include "logic/model/Plant.h"

namespace logic {

Plant::Plant(PlantType type, Vec2 position, float width, float height, Cell cell, const PlantStats& stats) : EntityModel(position, width, height),
    cell(cell), health(stats.health), type(type)
    {}

//       when health is 0 or less (instead of setting dead yourself), so Died is the last event.
void Plant::takeDamage(int damage) {
    if (isDead()){return;}
    Event event = makeEvent(EventType::Damaged);
    health -= damage;
    event.value = health;
    notifyObservers(event);
    if (health <= 0){kill();}
}

void Plant::kill() {
    if (isDead()){return;}
    dead = true;
    notifyObservers(makeEvent(EventType::Died));
}

Event Plant::makeEvent(EventType eventType) const {
    Event event = EntityModel::makeEvent(eventType);
    event.identifier = plantName(type);
    event.lane = cell.row;
    event.column = cell.column;
    return event;
    //       (plantName of the member 'type'), lane (the row of the cell) and the column.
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
