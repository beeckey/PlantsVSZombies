#include "headless/TraceObserver.h"
#include "logic/core/Types.h"

namespace headless {

TraceObserver::TraceObserver(std::ostream& out) : out{out}{
}

void TraceObserver::onEvent(const logic::Event& event) {
    switch (event.type) {
        case logic::EventType::SunCreated:
            out << tick << " sun " << event.entityId <<  " created\n";
            break;
        case logic::EventType::ZombieSpawned:
            out << tick << " zombie " << event.identifier << " spawned in lane " << event.lane << '\n';
            break;
        case logic::EventType::PlantPlaced:
            out << tick << " plant " << event.identifier << " placed at " << event.lane << ' ' << event.column << '\n';
            break;
        case logic::EventType::MowerTriggered:
            out << tick << " lawn mower triggered in lane " << event.lane << '\n';
            break;
        case logic::EventType::Died:
            if (logic::zombieTypeFromName(event.identifier)) {
                out << tick << " zombie " << event.identifier << " killed in lane " << event.lane << '\n';
            } else if (logic::plantTypeFromName(event.identifier)) {
                out << tick << " plant " << event.identifier << " destroyed at " << event.lane << ' ' << event.column << '\n';
            }
            break;
        default:
            break;
    }
}

void TraceObserver::setTick(int tick) {
    this -> tick = tick;
}

} // namespace headless
