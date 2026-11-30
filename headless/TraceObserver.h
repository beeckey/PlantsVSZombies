#ifndef PVZ_HEADLESS_TRACEOBSERVER_H
#define PVZ_HEADLESS_TRACEOBSERVER_H

#include "logic/core/Event.h"
#include "logic/core/Observer.h"

#include <ostream>

namespace headless {

// With --trace: one line per important event, each starting with its tick, so a replay can be written
// without guessing (e.g. when sun 3 appears). An event doesn't know its tick, so the runner tells the
// trace the tick before every tick (setTick). The lines:
//   <tick> sun <id> created
//   <tick> zombie <Zombie> spawned in lane <lane>
//   <tick> zombie <Zombie> killed in lane <lane>
//   <tick> plant <Plant> placed at <row> <column>
//   <tick> plant <Plant> destroyed at <row> <column>
//   <tick> lawn mower triggered in lane <lane>
// Every other event prints nothing.
class TraceObserver final : public logic::Observer {
public:
    explicit TraceObserver(std::ostream& out);

    void onEvent(const logic::Event& event) override;

    void setTick(int tick);

private:
    std::ostream& out;
    int tick = 0;
};

} // namespace headless

#endif // PVZ_HEADLESS_TRACEOBSERVER_H
