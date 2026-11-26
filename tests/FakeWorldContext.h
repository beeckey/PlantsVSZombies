#ifndef PVZ_TESTS_FAKEWORLDCONTEXT_H
#define PVZ_TESTS_FAKEWORLDCONTEXT_H

#include "logic/model/Plant.h"
#include "logic/model/Zombie.h"
#include "logic/world/WorldContext.h"

#include <vector>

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

    // The test decides whether there is a zombie ahead; the fake remembers what it was asked.
    bool zombieAhead = false;
    int lastAskedLane = -1;
    float lastAskedX = 0.0f;

    bool hasZombieAhead(int lane, float x) override {
        lastAskedLane = lane;
        lastAskedX = x;
        return zombieAhead;
    }

    // What spawnProjectile was called with.
    int shotCount = 0;
    logic::Shot lastShot;

    // Doesn't make a Projectile: it only remembers the shot.
    void spawnProjectile(const logic::Shot& shot) override {
        ++shotCount;
        lastShot = shot;
    }

    // The zombie every projectile hits; nullptr means nothing to hit. Like plantInFrontOf,
    // it doesn't look at positions: the test decides.
    logic::Zombie* zombie = nullptr;

    // Like the real World: only a living zombie counts.
    logic::Zombie* zombieHitBy(const logic::Projectile& /*projectile*/) override {
        if (zombie == nullptr || zombie->isDead()) {
            return nullptr;
        }
        return zombie;
    }

    // The plant every projectile flies through; nullptr means none.
    // (A separate member from `plant`, so zombie tests and projectile tests don't get in each other's way.)
    logic::Plant* passedPlant = nullptr;

    // Like the real World: only a living plant counts.
    logic::Plant* plantPassedBy(const logic::Projectile& /*projectile*/) override {
        if (passedPlant == nullptr || passedPlant->isDead()) {
            return nullptr;
        }
        return passedPlant;
    }

    // The zombies every lawn mower touches; the test decides. Like the real World: only living ones.
    std::vector<logic::Zombie*> mowedZombies;

    std::vector<logic::Zombie*> zombiesHitBy(const logic::LawnMower& /*mower*/) override {
        std::vector<logic::Zombie*> living;
        for (logic::Zombie* zombie : mowedZombies) {
            if (!zombie->isDead()) {
                living.push_back(zombie);
            }
        }
        return living;
    }
};

} // namespace tests

#endif // PVZ_TESTS_FAKEWORLDCONTEXT_H
