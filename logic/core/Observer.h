#ifndef PVZ_LOGIC_CORE_OBSERVER_H
#define PVZ_LOGIC_CORE_OBSERVER_H

#include "logic/core/Event.h"

namespace logic {

// Something that wants to hear what happens to a Subject: the views (animations), Score, and the
// headless TraceObserver / SummaryObserver. They all get the same Events.
class Observer {
public:
    virtual ~Observer() = default;

    // Called by the Subject every time something happens to it.
    virtual void onEvent(const Event& event) = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_CORE_OBSERVER_H
