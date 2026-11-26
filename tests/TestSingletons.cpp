#include "logic/util/Random.h"
#include "logic/util/Stopwatch.h"
#include "tests/TestHelpers.h"

#include <chrono>
#include <thread>
#include <type_traits>
#include <vector>

using logic::Random;
using logic::Stopwatch;
using tests::check;

namespace {

// SINGLETON ========================================================================================

// getInstance() always gives the very same object (same address), not a new one each time.
void testOneInstance() {
    check(&Random::getInstance() == &Random::getInstance(), "Random: always the same instance");
    check(&Stopwatch::getInstance() == &Stopwatch::getInstance(), "Stopwatch: always the same instance");
}

// Nobody can make a second one: no copying, no moving (checked by the compiler).
void testNotCopyable() {
    check(!std::is_copy_constructible_v<Random> && !std::is_move_constructible_v<Random>,
          "Random can't be copied or moved");
    check(!std::is_copy_constructible_v<Stopwatch> && !std::is_move_constructible_v<Stopwatch>,
          "Stopwatch can't be copied or moved");
    check(!std::is_default_constructible_v<Random> && !std::is_default_constructible_v<Stopwatch>,
          "the constructors are private: only getInstance() makes one");
}

// RANDOM ===========================================================================================

std::vector<int> draw(int count) {
    std::vector<int> numbers;
    for (int i = 0; i < count; ++i) {
        numbers.push_back(Random::getInstance().getInt(0, 1000));
    }
    return numbers;
}

// The whole point for replays: the same seed gives exactly the same numbers.
void testSameSeedSameNumbers() {
    Random::getInstance().seed(42);
    const std::vector<int> first = draw(20);
    Random::getInstance().seed(42);
    const std::vector<int> second = draw(20);
    check(first == second, "same seed: the same 20 numbers");
}

void testOtherSeedOtherNumbers() {
    Random::getInstance().seed(42);
    const std::vector<int> first = draw(20);
    Random::getInstance().seed(43);
    const std::vector<int> second = draw(20);
    check(first != second, "another seed: other numbers");
}

// getInt includes both ends (a lane: 0 to 4), and never goes outside.
void testIntRange() {
    Random::getInstance().seed(1);
    bool sawMin = false;
    bool sawMax = false;
    bool outside = false;
    for (int i = 0; i < 1000; ++i) {
        const int lane = Random::getInstance().getInt(0, 4);
        sawMin = sawMin || lane == 0;
        sawMax = sawMax || lane == 4;
        outside = outside || lane < 0 || lane > 4;
    }
    check(!outside, "getInt(0, 4) stays within 0-4");
    check(sawMin && sawMax, "getInt(0, 4) gives 0 and 4 too (both ends included)");
    check(Random::getInstance().getInt(3, 3) == 3, "getInt(3, 3) can only be 3");
}

void testFloatRange() {
    Random::getInstance().seed(1);
    bool outside = false;
    for (int i = 0; i < 1000; ++i) {
        const float x = Random::getInstance().getFloat(-0.8f, 0.8f);
        outside = outside || x < -0.8f || x > 0.8f;
    }
    check(!outside, "getFloat(-0.8, 0.8) stays within the range");
}

// STOPWATCH ========================================================================================

// A lap is never negative, and is about as long as the time that really passed.
void testLapMeasuresTime() {
    Stopwatch& stopwatch = Stopwatch::getInstance();
    (void)stopwatch.lap(); // start a fresh lap
    std::this_thread::sleep_for(std::chrono::milliseconds{50});
    const float elapsed = stopwatch.lap();
    check(elapsed >= 0.045f, "slept 50 ms: the lap is at least ~0.05 s");
    check(elapsed < 1.0f, "and not wildly more (in seconds, not milliseconds)");
}

// lap() starts a new lap: right after one, the next one is (almost) 0.
void testLapRestarts() {
    Stopwatch& stopwatch = Stopwatch::getInstance();
    std::this_thread::sleep_for(std::chrono::milliseconds{20});
    (void)stopwatch.lap();
    const float next = stopwatch.lap();
    check(next >= 0.0f, "a lap is never negative");
    check(next < 0.01f, "right after a lap, the new lap is almost 0 (it restarted)");
}

} // namespace

int main() {
    testOneInstance();
    testNotCopyable();
    testSameSeedSameNumbers();
    testOtherSeedOtherNumbers();
    testIntRange();
    testFloatRange();
    testLapMeasuresTime();
    testLapRestarts();
    return tests::result();
}
