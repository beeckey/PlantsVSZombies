#ifndef PVZ_TESTS_RECORDINGOBSERVER_H
#define PVZ_TESTS_RECORDINGOBSERVER_H

#include "logic/core/Event.h"
#include "logic/core/Observer.h"

#include <vector>

namespace tests {

// An observer for tests: it remembers every event it gets, in order.
class RecordingObserver : public logic::Observer {
public:
    void onEvent(const logic::Event& event) override {
        received.push_back(event);
    }

    // How many events of this type were received.
    [[nodiscard]] int count(logic::EventType type) const {
        int result = 0;
        for (const logic::Event& event : received) {
            if (event.type == type) {
                ++result;
            }
        }
        return result;
    }

    // The position of the first event of this type in 'received', or -1 if there is none.
    [[nodiscard]] int indexOf(logic::EventType type) const {
        for (int i = 0; i < static_cast<int>(received.size()); ++i) {
            if (received[i].type == type) {
                return i;
            }
        }
        return -1;
    }

    // The first event of this type (call count() first: it must exist).
    [[nodiscard]] const logic::Event& first(logic::EventType type) const {
        return received[indexOf(type)];
    }

    std::vector<logic::Event> received;
};

} // namespace tests

#endif // PVZ_TESTS_RECORDINGOBSERVER_H
