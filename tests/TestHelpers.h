#ifndef PVZ_TESTS_TESTHELPERS_H
#define PVZ_TESTS_TESTHELPERS_H

#include <cmath>
#include <iostream>
#include <string>

namespace tests {

// Number of checks that failed; main returns this, so ctest fails if it isn't 0.
inline int failures = 0;

// Total number of checks that ran, to print how many passed.
inline int checks = 0;

// Checks a condition and prints the test name if it is false.
inline void check(bool condition, const std::string& name) {
    ++checks;
    if (!condition) {
        std::cerr << "FAILED: " << name << '\n';
        ++failures;
    }
}

// Compares floats with a small margin, because of rounding errors.
// Very small values (like speeds per tick) need a smaller margin.
inline bool almostEqual(float a, float b, float margin = 0.0001f) {
    return std::fabs(a - b) < margin;
}

// Prints how many checks passed and returns the exit code for main.
inline int result() {
    std::cout << (checks - failures) << "/" << checks << " checks passed";
    if (failures > 0) {
        std::cout << " (" << failures << " failed)";
    }
    std::cout << '\n';
    return failures;
}

} // namespace tests

#endif // PVZ_TESTS_TESTHELPERS_H
