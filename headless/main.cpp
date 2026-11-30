#include "headless/ReplayRunner.h"
#include "logic/errors/PvzError.h"

#include <iostream>
#include <string>
#include <vector>

// pvz_headless --stats config/stats.json --level levels/level1.json --seed 42 --replay replays/test1.txt [--trace]
// Exit code 0 when the level was played to the end (won or lost), 1 for any error (printed to stderr).
int main(int argc, char* argv[]) {
    try {
        const std::vector<std::string> arguments{argv + 1, argv + argc};   // everything after the program name
        const headless::RunOptions options = headless::ReplayRunner::parseArguments(arguments);
        const headless::ReplayRunner runner{options};
        runner.run(std::cout);
        return 0;
    } catch (const logic::PvzError& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
