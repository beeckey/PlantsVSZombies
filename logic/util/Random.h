#ifndef PVZ_LOGIC_UTIL_RANDOM_H
#define PVZ_LOGIC_UTIL_RANDOM_H

#include <random>

namespace logic {

// All randomness of the game logic (lanes of "random" zombies, where sky sun falls) goes through this
// one generator. It is seedable, so the same seed gives exactly the same game (replays).
// Singleton: there is exactly one, reachable from everywhere with Random::getInstance().
// Only the game logic may use it: visual effects must not draw from it, or replays would differ.
class Random {
public:
    // The one instance. Made the first time it is asked (a static local: no new, no raw pointer).
    static Random& getInstance();

    // A singleton can't be copied or moved, otherwise there would be two.
    Random(const Random&) = delete;
    Random& operator=(const Random&) = delete;
    Random(Random&&) = delete;
    Random& operator=(Random&&) = delete;

    // Restarts the sequence: the headless executable uses the seed it is given, the GUI std::random_device.
    void seed(unsigned int seed);

    // A whole number from min to max, both included (a lane: getInt(0, ROWS - 1)).
    [[nodiscard]] int getInt(int min, int max);
    // A number from min to max (where a sky sun falls).
    [[nodiscard]] float getFloat(float min, float max);

private:
    Random() = default; // private: only getInstance() can make it

    std::mt19937 generator;
};

} // namespace logic

#endif // PVZ_LOGIC_UTIL_RANDOM_H
