#ifndef PVZ_TESTS_FAKEWORLDCONTEXT_H
#define PVZ_TESTS_FAKEWORLDCONTEXT_H

#include "logic/model/Plant.h"
#include "logic/world/WorldContext.h"

namespace tests {

// A WorldContext for tests: the test decides which plant the zombies touch.
class FakeWorldContext : public logic::WorldContext {
public:
    // The plant every zombie touches; nullptr means nothing in front of them.
    logic::Plant* plant = nullptr;

    // Like the real World: only a living plant counts.
    logic::Plant* plantInFrontOf(const logic::Zombie& /*zombie*/) override {
        if (plant == nullptr || plant->isDead()) {
            return nullptr;
        }
        return plant;
    }

    // What explode was called with, so a test can check that a plant exploded and where.
    int explosionCount = 0;
    logic::Cell lastExplosionCenter;
    int lastExplosionRadius = -1;

    // Doesn't kill anything: it only remembers that it was called.
    // (A test that needs the killing can derive from this and override it.)
    void explode(logic::Cell center, int radius) override {
        ++explosionCount;
        lastExplosionCenter = center;
        lastExplosionRadius = radius;
    }

    // What spawnSun was called with.
    int sunCount = 0;
    logic::Vec2 lastSunPosition;

    // Doesn't make a Sun: it only remembers that it was called.
    void spawnSun(logic::Vec2 position) override {
        ++sunCount;
        lastSunPosition = position;
    }
};

} // namespace tests

#endif // PVZ_TESTS_FAKEWORLDCONTEXT_H
