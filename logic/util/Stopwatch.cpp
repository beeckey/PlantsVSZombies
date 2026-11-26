#include "logic/util/Stopwatch.h"

namespace logic {

Stopwatch& Stopwatch::getInstance() {
    static Stopwatch instance;
    return instance;
}

Stopwatch::Stopwatch() {
    lapStart = std::chrono::steady_clock::now();
}

float Stopwatch::lap() {
    // 1.What time is it now?
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

    // 2. How long did the round take?
    const std::chrono::duration<float> elapsed = now - lapStart;

    // 3. Next round starts now
    lapStart = now;

    // 4. return amount of seconds
    return elapsed.count();
}

} // namespace logic
