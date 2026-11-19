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
};

} // namespace tests

#endif // PVZ_TESTS_FAKEWORLDCONTEXT_H
