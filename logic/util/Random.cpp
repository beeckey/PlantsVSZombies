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
    // generator() gives a whole number from 0 to 2^32 - 1, the same on every platform.
    // % range gives 0 .. range - 1; + min shifts it to min .. max.
    const std::uint32_t range = static_cast<std::uint32_t>(max - min) + 1; //+1 cause both borders count
    return min + static_cast<int>(generator() % range);
}

float Random::getFloat(float min, float max) {
    // generator() / 2^32 gives a number from 0 (included) to 1 (not included), the same on every platform.
    const double fraction = static_cast<double>(generator()) / 4294967296.0;
    //double cause float cant save all possible
    //numbers from 0 to 4 billion precisely, double can.
    return min + static_cast<float>(fraction * static_cast<double>(max - min));
}

} // namespace logic
