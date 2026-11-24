#include "logic/core/Event.h"
#include "logic/core/Observer.h"
#include "logic/core/Subject.h"
#include "tests/TestHelpers.h"

#include <memory>
#include <vector>

using logic::Event;
using logic::EventType;
using logic::Observer;
using logic::Subject;
using tests::check;

namespace {

// notifyObservers is protected (only the subject decides when something happens),
// so the test needs a small subject that can send an event on request.
class TestSubject : public Subject {
public:
    void send(const Event& event) {
        notifyObservers(event);
    }
};

// Remembers every event it gets.
class RecordingObserver : public Observer {
public:
    void onEvent(const Event& event) override {
        received.push_back(event);
    }

    std::vector<Event> received;
};

Event makeEvent(EventType type, int value = 0) {
    Event event;
    event.type = type;
    event.value = value;
    return event;
}

// The defaults: every field has a value, "not applicable" is -1.
void testEventDefaults() {
    const Event event;
    check(event.type == EventType::Moved, "default type");
    check(event.identifier.empty(), "no identifier by default");
    check(event.value == 0 && event.x == 0.0f && event.y == 0.0f, "numbers start at 0");
    check(event.lane == -1 && event.entityId == -1, "lane and entityId: -1 means not applicable");
}

void testNoObservers() {
    TestSubject subject;
    subject.send(makeEvent(EventType::Died)); // must simply do nothing
    check(true, "sending without observers doesn't crash");
}

// The observer gets exactly the event that was sent, with all its fields.
void testOneObserver() {
    TestSubject subject;
    auto observer = std::make_shared<RecordingObserver>();
    subject.addObserver(observer);

    Event event;
    event.type = EventType::Moved;
    event.x = 0.25f;
    event.y = -0.5f;
    event.identifier = "Basic";
    event.lane = 3;
    subject.send(event);

    check(observer->received.size() == 1, "one event received");
    const Event& got = observer->received.front();
    check(got.type == EventType::Moved, "type arrives");
    check(got.x == 0.25f && got.y == -0.5f, "position arrives");
    check(got.identifier == "Basic", "identifier arrives");
    check(got.lane == 3, "lane arrives");
}

// Every observer gets every event, in the order they were sent.
void testTwoObservers() {
    TestSubject subject;
    auto view = std::make_shared<RecordingObserver>();
    auto score = std::make_shared<RecordingObserver>();
    subject.addObserver(view);
    subject.addObserver(score);

    subject.send(makeEvent(EventType::Damaged, 1));
    subject.send(makeEvent(EventType::Died, 2));

    check(view->received.size() == 2 && score->received.size() == 2, "both observers get both events");
    check(view->received[0].value == 1 && view->received[1].value == 2, "in the order they were sent");
    check(score->received[1].type == EventType::Died, "the second observer gets the same events");
}

// The subject doesn't keep an observer alive (weak_ptr): a destroyed observer is skipped.
void testDestroyedObserverSkipped() {
    TestSubject subject;
    auto stays = std::make_shared<RecordingObserver>();
    auto view = std::make_shared<RecordingObserver>();
    std::weak_ptr<RecordingObserver> watch = view;
    subject.addObserver(stays);
    subject.addObserver(view);

    view.reset(); // the view is destroyed (e.g. the GUI removed it)
    check(watch.expired(), "the subject didn't keep the observer alive");

    subject.send(makeEvent(EventType::Moved));
    check(stays->received.size() == 1, "the other observer still gets the event");

    subject.send(makeEvent(EventType::Moved));
    check(stays->received.size() == 2, "and keeps getting events");
}

// An observer added later only gets the events sent after that.
void testAddedLater() {
    TestSubject subject;
    auto first = std::make_shared<RecordingObserver>();
    subject.addObserver(first);
    subject.send(makeEvent(EventType::Moved));

    auto late = std::make_shared<RecordingObserver>();
    subject.addObserver(late);
    subject.send(makeEvent(EventType::Shot));

    check(first->received.size() == 2, "the first observer got both");
    check(late->received.size() == 1 && late->received[0].type == EventType::Shot, "the late one only the second");
}

} // namespace

int main() {
    testEventDefaults();
    testNoObservers();
    testOneObserver();
    testTwoObservers();
    testDestroyedObserverSkipped();
    testAddedLater();
    return tests::result();
}
