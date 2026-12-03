#ifndef PVZ_LOGIC_CORE_EVENT_H
#define PVZ_LOGIC_CORE_EVENT_H

#include "logic/core/Types.h"
#include <string_view>

namespace logic {

// Everything that can happen in the game and that a view, the Score or the trace wants to know.
enum class EventType {Moved, StateChanged, Damaged, ArmourLost, SlowStarted, SlowEnded, Shot, Exploded, Died,
    ZombieSpawned, PlantPlaced, SunCreated, SunCollected, MowerTriggered, LevelCleared
};

// One thing that happened. Every event uses the fields it needs; the others keep their default.
struct Event {
    EventType type = EventType::Moved;    // what happened
    std::string_view identifier;          // which kind: "Basic", "Peashooter", or a state name like "Eating"
    float x = 0.0f;                       // where (Moved, Exploded)
    float y = 0.0f;
    int value = 0;                        // a number: health left, sun value, ...
    int lane = -1;                        // which lane, -1 = not about a lane
    int column = -1;
    int entityId = -1;                    // which entity (the sun id), -1 = none
    // TODO: field: the armour left (int armour = -1): every event of a zombie carries it (0 when it has none), -1 = not about armour
    DeathCause cause = DeathCause::Plant; // why it died (only for Died)
    int armour = -1; //armour left (zombies)
};

} // namespace logic

#endif // PVZ_LOGIC_CORE_EVENT_H
