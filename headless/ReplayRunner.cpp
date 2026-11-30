#include "headless/ReplayRunner.h"
#include "headless/HeadlessFactory.h"
#include "headless/ReplayParser.h"
#include "headless/SummaryObserver.h"
#include "headless/TraceObserver.h"
#include "logic/config/ConfigLoader.h"
#include "logic/errors/InvalidActionError.h"
#include "logic/errors/PvzError.h"
#include "logic/errors/ReplayError.h"
#include "logic/score/Score.h"
#include "logic/util/Random.h"
#include "logic/world/World.h"

#include <charconv>
#include <memory>

namespace headless {

RunOptions ReplayRunner::parseArguments(const std::vector<std::string>& arguments) {
    RunOptions options;
    bool hasStats = false;
    bool hasLevel = false;
    bool hasSeed = false;
    bool hasReplay = false;

    for (std::size_t i = 0; i < arguments.size(); ++i) {
        const std::string& flag = arguments[i];
        if (flag == "--trace") {
            options.trace = true;
            continue;                                  // --trace has no value
        }
        if (i + 1 >= arguments.size()) {
            throw logic::PvzError{"missing value after " + flag};               // <- FOUT 1
        }
        const std::string& value = arguments[i + 1];
        ++i;                                            // value is used, skip it in the loop

        if (flag == "--stats") {
            options.statsPath = value;
            hasStats = true;
        } else if (flag == "--level") {
            options.levelPath = value;
            hasLevel = true;
        } else if (flag == "--replay") {
            options.replayPath = value;
            hasReplay = true;
        } else if (flag == "--seed") {
            const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), options.seed);
            if (error != std::errc{} or end != value.data() + value.size()) {
                throw logic::PvzError{"--seed must be a whole number"};       // <- FOUT 2
            }
            hasSeed = true;
        } else {
            throw logic::PvzError{"unknown argument " + flag};                // <- FOUT 3
        }
    }

    if (!hasStats or !hasLevel or !hasSeed or !hasReplay) {
        throw logic::PvzError{"--stats, --level, --seed and --replay are required"};   // <- FOUT 4
    }
    return options;
}

ReplayRunner::ReplayRunner(RunOptions options) : options {std::move(options)}{
}

void ReplayRunner::run(std::ostream& out) const {
    // STEP 1: read 2 config files
    const auto stats = std::make_shared<const logic::Stats>(logic::ConfigLoader::loadStats(options.statsPath));
    const logic::LevelConfig level = logic::ConfigLoader::loadLevel(options.levelPath);

    // STEP 2: Random seeding, same seed equals same game
    logic::Random::getInstance().seed(options.seed);

    // STEP 3: read replay file (a list of actions)
    const std::vector<TimedCommand> commands = ReplayParser::parse(options.replayPath);

    // STEP 4: create world (with factory without graphics)
    auto factory = std::make_shared<HeadlessFactory>(stats);
    logic::World world{stats, level, factory};

    // STEP 5: observers gotta watch
    auto score = std::make_shared<logic::Score>(stats);
    auto summary = std::make_shared<SummaryObserver>();
    world.addObserverToAll(score);
    world.addObserverToAll(summary);
    std::shared_ptr<TraceObserver> trace;                // empty, except --trace is asked
    if (options.trace) {
        trace = std::make_shared<TraceObserver>(out);
        world.addObserverToAll(trace);
    }

    // STEP 6: play, tick by tick, until level is finished
    std::size_t next = 0;                                // index of next command
    while (!world.isCleared() and !world.isLost()) {
        if (trace) { trace->setTick(world.getTick()); }

        // first all actions of THIS tick (step 0 of the tick-sequence)
        while (next < commands.size() and commands[next].tick == world.getTick()) {
            try {
                commands[next].command->execute(world);
            } catch (const logic::InvalidActionError& error) {
                throw logic::ReplayError{commands[next].line, error.what()};
            }
            ++next;
        }

        // the tick itself
        world.update();
    }

    // STEP 7: print summary
    summary->print(out, world, *score);
}

} // namespace headless
