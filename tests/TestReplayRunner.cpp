#include "headless/ReplayRunner.h"
#include "logic/errors/ConfigError.h"
#include "logic/errors/PvzError.h"
#include "logic/errors/ReplayError.h"
#include "tests/TestHelpers.h"

#include <exception>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using headless::ReplayRunner;
using headless::RunOptions;
using tests::check;

namespace {

// HELPERS ==========================================================================================

std::string writeTempFile(const std::string& name, const std::string& content) {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / name;
    std::ofstream file{path};
    file << content;
    return path.string();
}

// A small level: one Basic in lane 2 at 5 s, a Conehead in a random lane at 10 s, sky sun every 10 s.
const std::string LEVEL = R"({ "starting_sun": 150, "sky_sun_interval": 10.0, "plants": ["Sunflower", "Peashooter"],
    "waves": [ { "time": 5.0, "zombies": [ { "type": "Basic", "lane": 2 } ] },
               { "time": 10.0, "zombies": [ { "type": "Conehead", "lane": "random" } ] } ] })";

struct RunResult {
    bool ran = false;
    bool replayError = false;
    bool configError = false;
    int line = -1;
    std::string output;
    std::string message;
};

RunResult runWith(const std::string& replay, unsigned int seed = 42, bool trace = false,
                  const std::string& level = LEVEL) {
    RunOptions options;
    options.statsPath = "config/stats.json";
    options.levelPath = writeTempFile("pvz_runner_level.json", level);
    options.replayPath = writeTempFile("pvz_runner_replay.txt", replay);
    options.seed = seed;
    options.trace = trace;

    RunResult result;
    std::ostringstream out;
    try {
        const ReplayRunner runner{options};
        runner.run(out);
        result.ran = true;
    } catch (const logic::ReplayError& error) {
        result.replayError = true;
        result.line = error.getLine();
        result.message = error.what();
    } catch (const logic::ConfigError& error) {
        result.configError = true;
        result.message = error.what();
    } catch (const std::exception& error) {
        result.message = error.what();
    }
    result.output = out.str();
    return result;
}

// What parseArguments did: the options, or the message of the error.
struct ArgumentsResult {
    bool parsed = false;
    RunOptions options;
    std::string message;
};

ArgumentsResult parse(const std::vector<std::string>& arguments) {
    ArgumentsResult result;
    try {
        result.options = ReplayRunner::parseArguments(arguments);
        result.parsed = true;
    } catch (const logic::PvzError& error) {
        result.message = error.what();
    }
    return result;
}

void checkArgumentsError(const std::vector<std::string>& arguments, const std::string& expected, const std::string& name) {
    const ArgumentsResult result = parse(arguments);
    check(!result.parsed, name + ": an error");
    check(result.message == expected, name + ": '" + expected + "' (got '" + result.message + "')");
}

// ARGUMENTS ========================================================================================

void testArguments() {
    const ArgumentsResult result =
        parse({"--stats", "s.json", "--level", "l.json", "--seed", "42", "--replay", "r.txt"});
    check(result.parsed, "the four arguments (got: " + result.message + ")");
    check(result.options.statsPath == "s.json" && result.options.levelPath == "l.json"
              && result.options.replayPath == "r.txt" && result.options.seed == 42,
          "every value in its place");
    check(!result.options.trace, "no --trace: no trace");
}

void testArgumentsAnyOrderAndTrace() {
    const ArgumentsResult result =
        parse({"--trace", "--replay", "r.txt", "--seed", "0", "--level", "l.json", "--stats", "s.json"});
    check(result.parsed && result.options.trace && result.options.seed == 0 && result.options.replayPath == "r.txt",
          "any order, with --trace, seed 0");
}

void testArgumentErrors() {
    const std::string required = "--stats, --level, --seed and --replay are required";
    checkArgumentsError({}, required, "no arguments");
    checkArgumentsError({"--stats", "s", "--level", "l", "--seed", "1"}, required, "no --replay");
    checkArgumentsError({"--level", "l", "--seed", "1", "--replay", "r"}, required, "no --stats");
    checkArgumentsError({"--stats", "s", "--level", "l", "--seed", "1", "--replay"}, "missing value after --replay",
                        "--replay without a value");
    checkArgumentsError({"--stats", "s", "--level", "l", "--seed", "1", "--replay", "r", "--fast", "yes"},
                        "unknown argument --fast", "an unknown argument");
    checkArgumentsError({"--stats", "s", "--level", "l", "--seed", "abc", "--replay", "r"},
                        "--seed must be a whole number", "seed abc");
    checkArgumentsError({"--stats", "s", "--level", "l", "--seed", "-5", "--replay", "r"},
                        "--seed must be a whole number", "seed -5");
    checkArgumentsError({"--stats", "s", "--level", "l", "--seed", "4x", "--replay", "r"},
                        "--seed must be a whole number", "seed 4x");
}

// RUNNING A LEVEL ==================================================================================

void testRunPrintsSummary() {
    const RunResult result = runWith("0 plant Peashooter 2 0\n");
    check(result.ran, "the level runs to the end (got: " + result.message + ")");
    check(result.output.starts_with("result: "), "the output is the summary (got:\n" + result.output + ")");
    check(result.output.find("killed Newspaper: ") != std::string::npos
              && result.output.find("lawn_mowers_used: ") != std::string::npos,
          "with every line");
}

// The whole point: the same files and seed give exactly the same output.
void testDeterministic() {
    const std::string replay = "0 plant Peashooter 2 0\n0 plant Sunflower 0 0\n";
    const RunResult first = runWith(replay, 7, true);
    const RunResult second = runWith(replay, 7, true);
    check(first.ran && first.output == second.output, "the same seed twice: exactly the same output, trace included");
}

// Another seed: the random lane of the Conehead can differ (not checked: it may be the same by chance),
// but it must still run to the end.
void testOtherSeedRuns() {
    check(runWith("0 plant Peashooter 2 0\n", 12345).ran, "another seed also runs to the end");
}

// No actions: the level just runs until it ends (here: lost or won by the mowers).
void testEmptyReplay() {
    const RunResult result = runWith("# nothing\n");
    check(result.ran, "an empty replay: the level runs on its own (got: " + result.message + ")");
    check(result.output.find("lawn_mowers_used: none") == std::string::npos, "without plants the mowers are needed");
}

void testTraceBeforeSummary() {
    const RunResult result = runWith("0 plant Peashooter 2 0\n", 42, true);
    check(result.output.starts_with("0 plant Peashooter placed at 2 0\n"), "the trace starts with the planting at tick 0");
    check(result.output.find("300 zombie Basic spawned in lane 2\n") != std::string::npos, "the wave at 5 s = tick 300");
    check(result.output.find("600 sun 0 created\n") != std::string::npos, "the first sky sun at 10 s = tick 600");
    const std::size_t summary = result.output.find("result: ");
    check(summary != std::string::npos && result.output.find(" created\n", summary) == std::string::npos,
          "the summary comes after the trace");

    const RunResult quiet = runWith("0 plant Peashooter 2 0\n", 42, false);
    check(quiet.output.starts_with("result: "), "without --trace: only the summary");
}

// A sun collected by its id, at a tick after it was created.
void testCollectSunFromTrace() {
    const RunResult result = runWith("0 plant Peashooter 2 0\n601 collect_sun 0\n");
    check(result.ran, "collect_sun 0 one tick after the sky sun was created works (got: " + result.message + ")");
    check(result.output.find("sun: 75\n") != std::string::npos, "50 left after the Peashooter + 25 from the sun");
}

// ERRORS ===========================================================================================

// An action the World doesn't allow: a ReplayError with the line of that action.
void testInvalidActionGetsItsLine() {
    const RunResult result = runWith("# two Peashooters at once\n0 plant Peashooter 2 0\n\n0 plant Peashooter 3 0\n");
    check(result.replayError, "a recharging packet: ReplayError (got: " + result.message + ")");
    check(result.line == 4, "on line 4");
    check(result.message == "replay line 4: Peashooter is still recharging", "message: " + result.message);
}

void testNotEnoughSun() {
    // 150 - 100 - 50 = 0 sun left; at tick 500 the Peashooter packet is ready again (cooldown 7.5 s), but there is no sun
    const RunResult result = runWith("0 plant Peashooter 2 0\n10 plant Sunflower 1 0\n500 plant Peashooter 3 0\n");
    check(result.message == "replay line 3: not enough sun for Peashooter",
          "not enough sun: the message of the assignment (got: " + result.message + ")");
}

void testCollectMissingSun() {
    const RunResult result = runWith("5 collect_sun 0\n");
    check(result.message == "replay line 1: sun 0 does not exist", "a sun that doesn't exist yet: " + result.message);
}

void testMalformedReplay() {
    const RunResult result = runWith("0 plant Peashooter 2 0\n5 dance\n");
    check(result.replayError && result.line == 2, "a malformed line is a ReplayError before the level even starts");
    check(result.output.empty(), "nothing was printed");
}

void testBadLevelFile() {
    const RunResult result = runWith("", 42, false, R"({ "starting_sun": 150 })");
    check(result.configError, "a broken level file: ConfigError (got: " + result.message + ")");
}

} // namespace

int main() {
    try {
        testArguments();
        testArgumentsAnyOrderAndTrace();
        testArgumentErrors();
        testRunPrintsSummary();
        testDeterministic();
        testOtherSeedRuns();
        testEmptyReplay();
        testTraceBeforeSummary();
        testCollectSunFromTrace();
        testInvalidActionGetsItsLine();
        testNotEnoughSun();
        testCollectMissingSun();
        testMalformedReplay();
        testBadLevelFile();
    } catch (const std::exception& error) {
        check(false, std::string("unexpected exception: ") + error.what());
    }
    return tests::result();
}
