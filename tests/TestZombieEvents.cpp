#include "logic/config/Stats.h"
#include "logic/core/Event.h"
#include "logic/core/Types.h"
#include "logic/model/Plant.h"
#include "logic/model/Zombie.h"
#include "tests/FakeWorldContext.h"
#include "tests/RecordingObserver.h"
#include "tests/TestHelpers.h"

#include <memory>

using logic::Cell;
using logic::DeathCause;
using logic::Event;
using logic::EventType;
using logic::Plant;
using logic::Vec2;
using logic::Zombie;
using logic::ZombieStats;
using logic::ZombieType;
using tests::almostEqual;
using tests::check;
using tests::RecordingObserver;

namespace {

ZombieStats makeStats(int health, int armour) {
    ZombieStats stats;
    stats.health = health;
    stats.armour = armour;
    stats.speed = 0.01f;
    stats.biteDamage = 50;
    stats.biteInterval = 30;
    return stats;
}

// A zombie in lane 2 at x = 0.5, with an observer attached.
struct Watched {
    explicit Watched(int health = 100, int armour = 0, ZombieType type = ZombieType::Basic)
        : zombie(type, Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 2, makeStats(health, armour)),
          observer(std::make_shared<RecordingObserver>()) {
        zombie.addObserver(observer);
    }

    Zombie zombie;
    std::shared_ptr<RecordingObserver> observer;
};

class TestPlant : public Plant {
public:
    TestPlant() : Plant(logic::PlantType::WallNut, Vec2{0.4f, 0.2f}, 0.2f, 0.3f, Cell{2, 6}, makePlantStats()) {}

    void update(logic::WorldContext& /*context*/) override {}

private:
    static logic::PlantStats makePlantStats() {
        logic::PlantStats stats;
        stats.health = 1000;
        return stats;
    }
};

// MOVED ==============================================================================================

// Every event carries who sent it: the zombie's identifier and lane (Zombie::makeEvent).
void testMovedEvent() {
    Watched watched;
    watched.zombie.move();

    check(watched.observer->count(EventType::Moved) == 1, "move() sends one Moved");
    const Event& event = watched.observer->first(EventType::Moved);
    check(event.identifier == "Basic", "Moved: identifier is the zombie's name");
    check(event.lane == 2, "Moved: the zombie's lane");
    check(almostEqual(event.x, 0.49f) && almostEqual(event.y, 0.2f), "Moved: the NEW position");
}

// The vault moves with move(float): the view must see that too.
void testMovedWhileVaulting() {
    Watched watched;
    watched.zombie.move(0.05f);

    check(watched.observer->count(EventType::Moved) == 1, "move(distance) sends Moved");
    check(almostEqual(watched.observer->first(EventType::Moved).x, 0.45f), "move(distance): the new position");
}

// The identifier is the zombie's own type, not always "Basic".
void testIdentifierIsType() {
    Watched watched(100, 50, ZombieType::Conehead);
    watched.zombie.move();
    check(watched.observer->first(EventType::Moved).identifier == "Conehead", "a Conehead sends \"Conehead\"");
}

// A walking tick: one Moved and no StateChanged.
void testWalkingTick() {
    Watched watched;
    tests::FakeWorldContext context;
    watched.zombie.update(context);

    check(watched.observer->count(EventType::Moved) == 1, "walking: one Moved per tick");
    check(watched.observer->count(EventType::StateChanged) == 0, "walking on: no StateChanged");
}

// STATE CHANGED ======================================================================================

// Reaching a plant: StateChanged with the name of the new state.
void testStateChangedToEating() {
    Watched watched;
    TestPlant plant;
    tests::FakeWorldContext context;
    context.plant = &plant;
    watched.zombie.update(context);

    check(watched.zombie.getStateName() == "Eating", "the zombie started eating");
    check(watched.observer->count(EventType::StateChanged) == 1, "one StateChanged");
    const Event& event = watched.observer->first(EventType::StateChanged);
    check(event.identifier == "Eating", "StateChanged: identifier is the new state");
    check(event.lane == 2, "StateChanged: the zombie's lane");
}

// Killed from outside: on its next update the zombie goes to Dying and says so.
void testStateChangedToDying() {
    Watched watched;
    tests::FakeWorldContext context;
    watched.zombie.kill(DeathCause::Plant);
    watched.zombie.update(context);

    check(watched.observer->count(EventType::StateChanged) == 1, "one StateChanged after kill");
    check(watched.observer->first(EventType::StateChanged).identifier == "Dying", "it's Dying");
    check(watched.observer->count(EventType::Moved) == 0, "a dead zombie doesn't move");

    watched.zombie.update(context);
    check(watched.observer->count(EventType::StateChanged) == 1, "staying Dying: no second StateChanged");
}

// DAMAGE, ARMOUR AND DEATH ===========================================================================

// Damaged carries the health that is LEFT (what a view can show), not the damage.
void testDamagedValueIsHealthLeft() {
    Watched watched;
    watched.zombie.takeDamage(30);

    check(watched.observer->count(EventType::Damaged) == 1, "one Damaged");
    const Event& event = watched.observer->first(EventType::Damaged);
    check(event.value == 70, "Damaged: value = health left (100 - 30)");
    check(event.identifier == "Basic" && event.lane == 2, "Damaged: identifier and lane");
    check(watched.observer->count(EventType::ArmourLost) == 0, "no armour, so no ArmourLost");
}

// A hit that only scratches the armour: still Damaged (the view can flash), health unchanged.
void testDamagedOnArmour() {
    Watched watched(100, 50);
    watched.zombie.takeDamage(20);

    check(watched.observer->count(EventType::Damaged) == 1, "a hit on the armour is still Damaged");
    check(watched.observer->first(EventType::Damaged).value == 100, "health untouched");
    check(watched.observer->count(EventType::ArmourLost) == 0, "armour not gone yet");
}

// Armour runs out exactly, and with damage left over: ArmourLost, then Damaged.
void testArmourLost() {
    Watched exact(100, 50);
    exact.zombie.takeDamage(50);
    check(exact.observer->count(EventType::ArmourLost) == 1, "armour gone exactly: ArmourLost");

    Watched overflow(100, 50);
    overflow.zombie.takeDamage(80);
    check(overflow.observer->count(EventType::ArmourLost) == 1, "armour gone with overflow: ArmourLost");
    check(overflow.observer->indexOf(EventType::ArmourLost) < overflow.observer->indexOf(EventType::Damaged),
          "ArmourLost comes before Damaged");
    check(overflow.observer->first(EventType::Damaged).value == 70, "overflow went to health (100 - 30)");

    overflow.zombie.takeDamage(10);
    check(overflow.observer->count(EventType::ArmourLost) == 1, "armour is only lost once");
}

// Every zombie event carries the armour left (a view shows a dented cone with it); 0 once it is gone.
void testArmourInEvents() {
    Watched watched(100, 90);
    watched.zombie.takeDamage(30);
    check(watched.observer->first(EventType::Damaged).armour == 60, "Damaged carries the armour left: 90 - 30 = 60");
    watched.zombie.takeDamage(100);
    check(watched.observer->first(EventType::ArmourLost).armour == 0, "ArmourLost: 0 armour left");
    check(watched.observer->received.back().type == EventType::Damaged && watched.observer->received.back().armour == 0,
          "the Damaged after it: 0 too");

    Watched basic(100, 0);
    basic.zombie.takeDamage(10);
    check(basic.observer->first(EventType::Damaged).armour == 0, "a zombie without armour sends 0 (not -1)");

    Watched mover(100, 40);
    tests::FakeWorldContext context;
    mover.zombie.update(context);
    check(mover.observer->count(EventType::Moved) > 0 && mover.observer->first(EventType::Moved).armour == 40,
          "other events (Moved) carry the armour as well");

    check(Event{}.armour == -1, "an event that isn't about a zombie: -1 (not about armour)");
}

// Deadly damage: Damaged first, Died last, and nothing after Died.
void testDeadlyDamageOrder() {
    Watched watched;
    watched.zombie.takeDamage(150);

    check(watched.observer->count(EventType::Damaged) == 1 && watched.observer->count(EventType::Died) == 1,
          "deadly hit: one Damaged and one Died");
    check(watched.observer->received.back().type == EventType::Died, "Died is the last event");
    const Event& died = watched.observer->first(EventType::Died);
    check(died.cause == DeathCause::Plant, "killed by damage: cause Plant");
    check(died.identifier == "Basic", "Died: the Score needs the zombie's name for the reward");
}

// kill() sends Died with its cause.
void testKillSendsDied() {
    Watched watched;
    watched.zombie.kill(DeathCause::LawnMower);

    check(watched.observer->count(EventType::Died) == 1, "kill sends Died");
    check(watched.observer->first(EventType::Died).cause == DeathCause::LawnMower, "with the cause it got");
}

// A zombie dies only once: no second Died, so no double reward.
void testDiesOnlyOnce() {
    Watched watched;
    watched.zombie.kill(DeathCause::Plant);
    watched.zombie.kill(DeathCause::LawnMower);
    watched.zombie.takeDamage(500);

    check(watched.observer->count(EventType::Died) == 1, "killed three times, one Died");
    check(watched.observer->first(EventType::Died).cause == DeathCause::Plant, "the first cause counts");
}

// A dead zombie that is hit again sends nothing: no event comes after Died.
void testNoEventsAfterDied() {
    Watched watched;
    watched.zombie.kill(DeathCause::Plant);
    const auto eventsAtDeath = watched.observer->received.size();
    watched.zombie.takeDamage(10);

    check(watched.observer->count(EventType::Damaged) == 0, "a dead zombie doesn't send Damaged");
    check(watched.observer->received.size() == eventsAtDeath, "nothing comes after Died");
}

// SLOW ===============================================================================================

// SlowStarted when slowed, SlowEnded exactly once when it runs out.
void testSlowEvents() {
    Watched watched;
    tests::FakeWorldContext context;
    watched.zombie.applySlow(0.5f, 3);
    check(watched.observer->count(EventType::SlowStarted) == 1, "applySlow sends SlowStarted");

    watched.zombie.update(context);
    watched.zombie.update(context);
    check(watched.observer->count(EventType::SlowEnded) == 0, "still slowed after 2 of 3 ticks");

    watched.zombie.update(context);
    check(watched.observer->count(EventType::SlowEnded) == 1, "SlowEnded on the 3rd tick");

    watched.zombie.update(context);
    watched.zombie.update(context);
    check(watched.observer->count(EventType::SlowEnded) == 1, "and only once");
}

// A zombie that was never slowed never says SlowEnded.
void testNoSlowEndedWithoutSlow() {
    Watched watched;
    tests::FakeWorldContext context;
    for (int tick = 0; tick < 10; ++tick) {
        watched.zombie.update(context);
    }
    check(watched.observer->count(EventType::SlowEnded) == 0, "never slowed: no SlowEnded");
}

// A new frozen pea restarts the slow: SlowStarted again, but SlowEnded only at the real end.
void testSlowRefreshed() {
    Watched watched;
    tests::FakeWorldContext context;
    watched.zombie.applySlow(0.5f, 2);
    watched.zombie.update(context);
    watched.zombie.applySlow(0.5f, 2);
    watched.zombie.update(context);
    check(watched.observer->count(EventType::SlowEnded) == 0, "refreshed: not ended yet");
    watched.zombie.update(context);
    check(watched.observer->count(EventType::SlowStarted) == 2, "two SlowStarted");
    check(watched.observer->count(EventType::SlowEnded) == 1, "one SlowEnded, at the end of the refresh");
}

} // namespace

int main() {
    testMovedEvent();
    testMovedWhileVaulting();
    testIdentifierIsType();
    testWalkingTick();
    testStateChangedToEating();
    testStateChangedToDying();
    testDamagedValueIsHealthLeft();
    testDamagedOnArmour();
    testArmourLost();
    testArmourInEvents();
    testDeadlyDamageOrder();
    testKillSendsDied();
    testDiesOnlyOnce();
    testNoEventsAfterDied();
    testSlowEvents();
    testNoSlowEndedWithoutSlow();
    testSlowRefreshed();
    return tests::result();
}
