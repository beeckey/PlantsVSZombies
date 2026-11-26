#ifndef PVZ_LOGIC_UTIL_STOPWATCH_H
#define PVZ_LOGIC_UTIL_STOPWATCH_H

#include <chrono>

namespace logic {

// Measures the real time between two frames of the game loop (deltaTime), with <chrono>.
// The game logic never sees it: the game loop uses it to decide how many fixed ticks (1/60 s) to run,
// and the views use it so animations last a fixed time. The headless executable doesn't need it.
// Singleton: there is exactly one, reachable from everywhere with Stopwatch::getInstance().
class Stopwatch {
public:
    static Stopwatch& getInstance();

    Stopwatch(const Stopwatch&) = delete;
    Stopwatch& operator=(const Stopwatch&) = delete;
    Stopwatch(Stopwatch&&) = delete;
    Stopwatch& operator=(Stopwatch&&) = delete;

    // The seconds since the previous lap (or since it was made), and starts a new lap.
    // Called once per frame: the result is that frame's deltaTime.
    float lap();

private:
    Stopwatch(); // private: only getInstance() can make it; starts the first lap

    std::chrono::steady_clock::time_point lapStart;
};

} // namespace logic

#endif // PVZ_LOGIC_UTIL_STOPWATCH_H
