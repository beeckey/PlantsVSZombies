#include "logic/model/plants/PotatoMine.h"
#include "logic/world/WorldContext.h"

namespace logic {


PotatoMine::PotatoMine(Vec2 position, float width, float height, Cell cell, const PlantStats& stats)
    : Plant(PlantType::PotatoMine, position, width, height, cell, stats), ticksUntilArmed(stats.armTime) {
}

//       so the view can show the armed mine.
void PotatoMine::update(WorldContext& context) {
    if (not isArmed()) {
        ticksUntilArmed --;
        if (ticksUntilArmed == 0) {
            Event eventArmed = makeEvent(EventType::StateChanged);
            eventArmed.identifier = "Armed";
            notifyObservers(eventArmed);
        }
    }
}

void PotatoMine::onZombieContact(WorldContext& context) {
    if (isArmed()) {
        context.explode(cell, 0);   //cell is protected in plant
        notifyObservers(makeEvent(EventType::Exploded));
        kill();                      //dead is protected in entitymodel, world cleans dead plants
    }
}

bool PotatoMine::isArmed() const {
    return ticksUntilArmed <= 0;
}

} // namespace logic
