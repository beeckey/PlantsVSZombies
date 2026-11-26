#include "logic/util/Random.h"

namespace logic {

Random& Random::getInstance() {
    static Random instance;   //is made at once, at first call, and lives till end
    return instance;
}

void Random::seed(unsigned int seed) {
    generator.seed(seed);
}

int Random::getInt(int min, int max) {
    std::uniform_int_distribution<int> distribution{min, max};
    return distribution(generator);
}

float Random::getFloat(float min, float max) {
    std::uniform_real_distribution<float> distribution{min, max};
    return distribution(generator);
}

} // namespace logic
