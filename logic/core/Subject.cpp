#include "logic/core/Subject.h"

namespace logic {

void Subject::addObserver(const std::shared_ptr<Observer>& observer) {
    observers.push_back(observer); //automatically changed to weak pointer
}

void Subject::notifyObservers(const Event& event) {
    //std::erase_if(list, question) loops through list & removes all 'true' cases
    std::erase_if(observers, [](const auto& observer) { return observer.expired(); });
    for (const std::weak_ptr<Observer>& observer : observers) {
        auto locked = observer.lock(); //shared ptr or empty if already gone
        if (locked) { //pointer is true if points at something
            locked -> onEvent(event);
        }
    }
}

} // namespace logic
