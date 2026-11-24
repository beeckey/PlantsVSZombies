#ifndef PVZ_LOGIC_CORE_SUBJECT_H
#define PVZ_LOGIC_CORE_SUBJECT_H

#include <memory>
#include "logic/core/Event.h"
#include "logic/core/Observer.h"
#include <vector>

namespace logic {

// Something others can observe: every EntityModel (and later the World, for level-wide events).
// It only holds weak_ptrs: a Subject doesn't keep its observers alive. When a view is destroyed,
// the Subject simply skips (and forgets) it.
class Subject {
public:
    virtual ~Subject() = default;

    void addObserver(const std::shared_ptr<Observer>& observer);

protected: // only the subject itself decides when something happened
    void notifyObservers(const Event& event);

private:
    std::vector<std::weak_ptr<Observer>> observers; //weak cause zombie may not keep its view alive
};

} // namespace logic

#endif // PVZ_LOGIC_CORE_SUBJECT_H
