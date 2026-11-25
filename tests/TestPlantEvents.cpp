#include "logic/config/Stats.h"
#include "logic/core/Event.h"
#include "logic/core/Types.h"
#include "logic/model/plants/CherryBomb.h"
#include "logic/model/plants/Peashooter.h"
#include "logic/model/plants/PotatoMine.h"
#include "logic/model/plants/SnowPea.h"
#include "logic/model/plants/WallNut.h"
#include "tests/FakeWorldContext.h"
#include "tests/RecordingObserver.h"
#include "tests/TestHelpers.h"

#include <memory>

using logic::Cell;
using logic::CherryBomb;
using logic::Event;
using logic::EventType;
using logic::Peashooter;
using logic::PlantStats;
using logic::PotatoMine;
using logic::SnowPea;
using logic::Vec2;
using logic::WallNut;
using tests::almostEqual;
using tests::check;
using tests::RecordingObserver;

namespace {

PlantStats makeStats() {
    PlantStats stats;
    stats.health = 100;
    stats.damage = 20;
    stats.fireInterval = 5;
    stats.slowFactor = 0.5f;
    stats.slowDuration = 60;
    stats.armTime = 3;
    stats.fuseTime = 3;
    return stats;
}

// Every plant stands in row 2, column 6, at (0.4, 0.2).
template <typename PlantClass>
PlantClass makePlant() {
    return PlantClass(Vec2{0.4f, 0.2f}, 0.2f, 0.3f, Cell{2, 6}, makeStats());
}

std::shared_ptr<RecordingObserver> watch(logic::Plant& plant) {
    auto observer = std::make_shared<RecordingObserver>();
    plant.addObserver(observer);
    return observer;
}

template <typename PlantClass>
void updateTicks(PlantClass& plant, tests::FakeWorldContext& context, int ticks) {
    for (int tick = 0; tick < ticks; ++tick) {
        plant.update(context);
    }
}

// MAKEEVENT ==========================================================================================

// Every plant event has its type, position, name, row and column (Plant::makeEvent on top of EntityModel's).
void testEventFields() {
    WallNut wallNut = makePlant<WallNut>();
    auto observer = watch(wallNut);
    wallNut.takeDamage(10);

    check(observer->count(EventType::Damaged) == 1, "the event arrives as Damaged (type filled in)");
    const Event& event = observer->first(EventType::Damaged);
    check(event.identifier == "WallNut", "identifier is the plant's name");
    check(event.lane == 2 && event.column == 6, "lane = row, column = column of the cell");
    check(almostEqual(event.x, 0.4f) && almostEqual(event.y, 0.2f), "the plant's position");
}

// A zombie event has no column: the default stays -1.
void testColumnDefault() {
    const Event event;
    check(event.column == -1, "column: -1 = not about a column");
}

// DAMAGE AND DEATH ===================================================================================

void testDamagedValueIsHealthLeft() {
    WallNut wallNut = makePlant<WallNut>();
    auto observer = watch(wallNut);
    wallNut.takeDamage(30);
    wallNut.takeDamage(30);

    check(observer->count(EventType::Damaged) == 2, "one Damaged per bite");
    check(observer->received[1].value == 40, "value = health left (100 - 30 - 30)");
    check(observer->count(EventType::Died) == 0, "still alive: no Died");
}

// Eaten: the last bite sends Damaged first, Died last, and nothing comes after.
void testEatenOrder() {
    WallNut wallNut = makePlant<WallNut>();
    auto observer = watch(wallNut);
    wallNut.takeDamage(150);

    check(wallNut.isDead(), "the plant is dead");
    check(observer->count(EventType::Died) == 1, "one Died");
    check(observer->indexOf(EventType::Damaged) < observer->indexOf(EventType::Died), "Damaged before Died");
    check(observer->first(EventType::Died).identifier == "WallNut", "Died: which plant (for the trace)");
    check(observer->first(EventType::Died).column == 6, "Died: its column (for the trace)");

    const auto eventsAtDeath = observer->received.size();
    wallNut.takeDamage(10);
    check(observer->received.size() == eventsAtDeath, "a dead plant sends nothing anymore");
}

// kill() is the one place a plant dies, and only once.
void testKillOnce() {
    WallNut wallNut = makePlant<WallNut>();
    auto observer = watch(wallNut);
    wallNut.kill();
    wallNut.kill();

    check(wallNut.isDead(), "kill() makes it dead");
    check(observer->count(EventType::Died) == 1, "killed twice, one Died");
}

// SHOOTERS ===========================================================================================

// A Shot event every time a pea is fired, and none without a zombie.
void testShotEvent() {
    Peashooter peashooter = makePlant<Peashooter>();
    auto observer = watch(peashooter);
    tests::FakeWorldContext context;

    updateTicks(peashooter, context, 20);
    check(observer->count(EventType::Shot) == 0, "no zombie ahead: no Shot");

    context.zombieAhead = true;
    updateTicks(peashooter, context, 10);
    check(observer->count(EventType::Shot) == 2, "two peas in 10 ticks: two Shot events");
    check(observer->count(EventType::Shot) == context.shotCount, "one Shot event per pea");
    check(observer->first(EventType::Shot).identifier == "Peashooter", "Shot: which plant shot");
}

// The SnowPea goes through the same ShooterPlant code, with its own name.
void testSnowPeaShot() {
    SnowPea snowPea = makePlant<SnowPea>();
    auto observer = watch(snowPea);
    tests::FakeWorldContext context;
    context.zombieAhead = true;
    updateTicks(snowPea, context, 5);

    check(observer->count(EventType::Shot) == 1, "the SnowPea sends Shot");
    check(observer->first(EventType::Shot).identifier == "SnowPea", "with \"SnowPea\"");
}

// POTATO MINE ========================================================================================

// "Armed" once, on the tick the mine becomes armed.
void testMineArmedEvent() {
    PotatoMine mine = makePlant<PotatoMine>();
    auto observer = watch(mine);
    tests::FakeWorldContext context;

    updateTicks(mine, context, 2);
    check(observer->count(EventType::StateChanged) == 0, "not armed yet: no event");

    mine.update(context);
    check(observer->count(EventType::StateChanged) == 1, "armed on tick 3: StateChanged");
    check(observer->first(EventType::StateChanged).identifier == "Armed", "identifier \"Armed\"");
    check(observer->first(EventType::StateChanged).column == 6, "with its cell");

    updateTicks(mine, context, 100);
    check(observer->count(EventType::StateChanged) == 1, "only once, not every tick it stays armed");
}

// An armed mine: Exploded first, Died last.
void testMineExplodes() {
    PotatoMine mine = makePlant<PotatoMine>();
    tests::FakeWorldContext context;
    updateTicks(mine, context, 3);
    auto observer = watch(mine);
    mine.onZombieContact(context);

    check(observer->count(EventType::Exploded) == 1 && observer->count(EventType::Died) == 1,
          "armed mine touched: Exploded and Died");
    check(observer->indexOf(EventType::Exploded) < observer->indexOf(EventType::Died), "Exploded before Died");
    check(observer->first(EventType::Exploded).identifier == "PotatoMine", "Exploded: which plant");
}

// An unarmed mine that is touched does nothing.
void testUnarmedMineSilent() {
    PotatoMine mine = makePlant<PotatoMine>();
    auto observer = watch(mine);
    tests::FakeWorldContext context;
    mine.onZombieContact(context);

    check(observer->count(EventType::Exploded) == 0 && observer->count(EventType::Died) == 0,
          "unarmed: no Exploded, no Died");
}

// CHERRY BOMB ========================================================================================

void testCherryBombExplodes() {
    CherryBomb bomb = makePlant<CherryBomb>();
    auto observer = watch(bomb);
    tests::FakeWorldContext context;

    updateTicks(bomb, context, 2);
    check(observer->count(EventType::Exploded) == 0, "fuse still burning: nothing");

    bomb.update(context);
    check(observer->count(EventType::Exploded) == 1 && observer->count(EventType::Died) == 1,
          "fuse done: Exploded and Died");
    check(observer->indexOf(EventType::Exploded) < observer->indexOf(EventType::Died), "Exploded before Died");

    updateTicks(bomb, context, 10);
    check(observer->count(EventType::Exploded) == 1, "explodes only once");
}

} // namespace

int main() {
    testEventFields();
    testColumnDefault();
    testDamagedValueIsHealthLeft();
    testEatenOrder();
    testKillOnce();
    testShotEvent();
    testSnowPeaShot();
    testMineArmedEvent();
    testMineExplodes();
    testUnarmedMineSilent();
    testCherryBombExplodes();
    return tests::result();
}
