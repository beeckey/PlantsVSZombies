#include "logic/config/Stats.h"
#include "logic/core/Event.h"
#include "logic/model/Sun.h"
#include "tests/FakeWorldContext.h"
#include "tests/RecordingObserver.h"
#include "tests/TestHelpers.h"

#include <memory>

using logic::Event;
using logic::EventType;
using logic::Sun;
using logic::SunStats;
using logic::Vec2;
using tests::almostEqual;
using tests::check;
using tests::RecordingObserver;

namespace {

// Simple numbers: 25 sun, lies still for 5 ticks, falls 0.1 per tick.
SunStats makeStats() {
    SunStats stats;
    stats.value = 25;
    stats.lifetime = 5;
    stats.fallSpeed = 0.1f;
    return stats;
}

// A sun from the sky: starts at y = -1.0 and lands on y = -0.5 (5 ticks of falling).
Sun makeSkySun(int id = 3) {
    return Sun(id, Vec2{0.2f, -1.0f}, 0.1f, 0.1f, -0.5f, makeStats());
}

// A Sunflower's sun: lands where it starts, so it lies still at once.
Sun makeSunflowerSun() {
    return Sun(0, Vec2{0.2f, 0.4f}, 0.1f, 0.1f, 0.4f, makeStats());
}

std::shared_ptr<RecordingObserver> watch(Sun& sun) {
    auto observer = std::make_shared<RecordingObserver>();
    sun.addObserver(observer);
    return observer;
}

void updateTicks(Sun& sun, int ticks) {
    tests::FakeWorldContext context;
    for (int tick = 0; tick < ticks; ++tick) {
        sun.update(context);
    }
}

// CONSTRUCTOR ========================================================================================

void testConstructor() {
    const Sun sun = makeSkySun(7);
    check(sun.getId() == 7, "id from the World");
    check(sun.getValue() == 25, "value from the stats");
    check(almostEqual(sun.getPosition().x, 0.2f) && almostEqual(sun.getPosition().y, -1.0f), "start position");
    check(!sun.isLanded(), "a sky sun starts in the air");
    check(!sun.isDead(), "starts alive");
}

void testSunflowerSunLanded() {
    const Sun sun = makeSunflowerSun();
    check(sun.isLanded(), "a Sunflower's sun lies still at once");
}

// FALLING ============================================================================================

// It falls fallSpeed per tick, straight down.
void testFalls() {
    Sun sun = makeSkySun();
    updateTicks(sun, 2);
    check(almostEqual(sun.getPosition().y, -0.8f), "2 ticks: fallen 2 * 0.1 (once per tick, not twice)");
    check(almostEqual(sun.getPosition().x, 0.2f), "x doesn't change");
    check(!sun.isLanded(), "still falling");
}

// It stops exactly on landingY, also when fallSpeed doesn't fit exactly.
void testLandsExactly() {
    SunStats stats = makeStats();
    stats.fallSpeed = 0.3f; // -1.0 -> -0.7 -> -0.4: would overshoot -0.5
    Sun sun(0, Vec2{0.2f, -1.0f}, 0.1f, 0.1f, -0.5f, stats);
    auto observer = watch(sun);
    updateTicks(sun, 2);
    check(sun.isLanded(), "landed after 2 ticks");
    check(almostEqual(sun.getPosition().y, -0.5f), "exactly on landingY, not past it");
    check(almostEqual(observer->received.back().y, -0.5f), "the view gets the corrected spot, not the overshoot (-0.4)");

    updateTicks(sun, 2);
    check(almostEqual(sun.getPosition().y, -0.5f), "a landed sun doesn't fall any further");
}

// LIFETIME ===========================================================================================

// The lifetime only counts while it lies still: falling takes no time off it.
void testLifetimeAfterLanding() {
    Sun sun = makeSkySun();
    updateTicks(sun, 5); // falls -1.0 -> -0.5: landed
    check(sun.isLanded() && !sun.isDead(), "landed after 5 ticks, still there");

    updateTicks(sun, 4);
    check(!sun.isDead(), "4 of its 5 ticks lying still: still there");
    updateTicks(sun, 1);
    check(sun.isDead(), "after 5 ticks lying still: gone");
}

void testSunflowerSunLifetime() {
    Sun sun = makeSunflowerSun();
    updateTicks(sun, 4);
    check(!sun.isDead(), "4 ticks: still there");
    updateTicks(sun, 1);
    check(sun.isDead(), "5 ticks: gone");
}

// COLLECTING =========================================================================================

void testCollect() {
    Sun sun = makeSunflowerSun();
    auto observer = watch(sun);
    sun.collect();

    check(sun.isDead(), "collected: gone");
    check(observer->count(EventType::SunCollected) == 1, "SunCollected sent");
    check(observer->first(EventType::SunCollected).value == 25, "SunCollected: value = how much sun");
    check(observer->indexOf(EventType::SunCollected) < observer->indexOf(EventType::Died), "SunCollected before Died");
}

// Collecting is allowed while it is still falling.
void testCollectWhileFalling() {
    Sun sun = makeSkySun();
    updateTicks(sun, 2);
    auto observer = watch(sun);
    sun.collect();
    check(sun.isDead() && observer->count(EventType::SunCollected) == 1, "a falling sun can be collected");
}

// A sun can only be collected once, and not after it expired: no double sun.
void testCollectOnce() {
    Sun sun = makeSunflowerSun();
    auto observer = watch(sun);
    sun.collect();
    sun.collect();
    check(observer->count(EventType::SunCollected) == 1, "collected twice: counted once");
    check(observer->count(EventType::Died) == 1, "one Died");

    Sun expired = makeSunflowerSun();
    auto expiredObserver = watch(expired);
    updateTicks(expired, 5);
    expired.collect();
    check(expiredObserver->count(EventType::SunCollected) == 0, "an expired sun can't be collected");
}

// EVENTS =============================================================================================

// Moved while falling (with the new position), nothing while lying still.
void testMovedEvents() {
    Sun sun = makeSkySun();
    auto observer = watch(sun);
    updateTicks(sun, 5);
    check(observer->count(EventType::Moved) == 5, "one Moved per tick of falling");
    check(almostEqual(observer->received.back().y, -0.5f), "the last Moved: on the landing spot");

    updateTicks(sun, 3);
    check(observer->count(EventType::Moved) == 5, "lying still: no more Moved");
}

void testEventFields() {
    Sun sun = makeSkySun(7);
    auto observer = watch(sun);
    updateTicks(sun, 1);
    const Event& event = observer->first(EventType::Moved);
    check(event.identifier == "Sun", "identifier \"Sun\"");
    check(event.entityId == 7, "entityId = the sun's id (for the trace and collect_sun)");
}

// Expired: Died once, nothing after.
void testExpiredDied() {
    Sun sun = makeSunflowerSun();
    auto observer = watch(sun);
    updateTicks(sun, 10);
    check(observer->count(EventType::Died) == 1, "expired: one Died");
    check(observer->received.back().type == EventType::Died, "nothing after Died");
}

} // namespace

int main() {
    testConstructor();
    testSunflowerSunLanded();
    testFalls();
    testLandsExactly();
    testLifetimeAfterLanding();
    testSunflowerSunLifetime();
    testCollect();
    testCollectWhileFalling();
    testCollectOnce();
    testMovedEvents();
    testEventFields();
    testExpiredDied();
    return tests::result();
}
