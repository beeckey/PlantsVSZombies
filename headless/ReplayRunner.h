#ifndef PVZ_HEADLESS_REPLAYRUNNER_H
#define PVZ_HEADLESS_REPLAYRUNNER_H

#include <ostream>
#include <string>
#include <vector>

namespace headless {

// What the command line asked for: --stats, --level, --seed and --replay (all four required), --trace optional.
struct RunOptions {
    std::string statsPath;
    std::string levelPath;
    std::string replayPath;
    unsigned int seed = 0;
    bool trace = false;
};

// Plays one level of the headless game, as fast as possible: loads the files, seeds Random, then every
// tick first executes the replay's actions of that tick and then updates the World, until the level is
// won or lost. When the replay has no more actions, the level just goes on. At the end the summary is
// printed (with --trace, the trace lines come first, while playing).
class ReplayRunner {
public:
    // The arguments after the program name, in any order. Throws a logic::PvzError with a usage message
    // when one is missing, unknown, without a value, or the seed isn't a whole number >= 0.
    [[nodiscard]] static RunOptions parseArguments(const std::vector<std::string>& arguments);

    explicit ReplayRunner(RunOptions options);

    // Plays the level and writes the trace (if asked) and the summary to out.
    // Throws a ConfigError (stats or level file) or a ReplayError ("replay line 4: not enough sun for
    // Peashooter": an InvalidActionError of the World gets the line number of its action).
    void run(std::ostream& out) const;

private:
    RunOptions options;
};

} // namespace headless

#endif // PVZ_HEADLESS_REPLAYRUNNER_H
