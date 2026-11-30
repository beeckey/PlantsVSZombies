#include "headless/ReplayParser.h"
#include "logic/config/LevelConfig.h"
#include "logic/errors/InvalidActionError.h"
#include "logic/errors/PvzError.h"
#include "logic/errors/ReplayError.h"
#include "logic/world/SeedBank.h"
#include "logic/world/World.h"
#include "tests/SpyFactory.h"
#include "tests/TestHelpers.h"

#include <exception>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using headless::ReplayParser;
using headless::TimedCommand;
using logic::ReplayError;
using tests::check;

namespace {

// HELPERS ==========================================================================================

struct ParseResult {
    bool parsed = false;
    bool replayError = false;
    int line = -1;
    std::string message;
    std::vector<TimedCommand> commands;
};

ParseResult parseText(const std::string& text) {
    ParseResult result;
    std::istringstream input{text};
    try {
        result.commands = ReplayParser::parse(input);
        result.parsed = true;
    } catch (const ReplayError& error) {
        result.replayError = true;
        result.line = error.getLine();
        result.message = error.what();
    } catch (const std::exception& error) {
        result.message = error.what();
    }
    return result;
}

// The text must give a ReplayError on exactly this line, with exactly this message.
void checkError(const std::string& text, int line, const std::string& message, const std::string& name) {
    const ParseResult result = parseText(text);
    check(result.replayError, name + ": a ReplayError (got: " + (result.parsed ? "no error" : result.message) + ")");
    check(result.line == line, name + ": line " + std::to_string(line) + " (got " + std::to_string(result.line) + ")");
    check(result.message == message, name + ": '" + message + "' (got '" + result.message + "')");
}

// A World to execute the parsed commands on: Sunflower and Peashooter, enough sun, a level that doesn't end.
struct TestWorld {
    tests::Setup setup = tests::makeSetup();
    logic::World world{setup.stats, makeLevel(), setup.factory};

    static logic::LevelConfig makeLevel() {
        logic::LevelConfig level;
        level.startingSun = 1000;
        level.availablePlants = {logic::PlantType::Sunflower, logic::PlantType::Peashooter};
        logic::Wave never;
        never.time = 1000000;
        level.waves.push_back(never);
        return level;
    }
};

// A VALID REPLAY ===================================================================================

void testValidReplay() {
    const ParseResult result = parseText("# my replay\n"
                                         "0 plant Sunflower 0 0\n"
                                         "\n"
                                         "120 plant Peashooter 2 3\n"
                                         "   \n"
                                         "120 shovel 0 0\n"
                                         "400 collect_sun 7\n");
    check(result.parsed, "a valid replay parses (got: " + result.message + ")");
    check(result.commands.size() == 4, "4 actions (the comment and empty lines are skipped)");
    if (result.commands.size() != 4) {
        return;
    }
    check(result.commands[0].tick == 0 && result.commands[1].tick == 120 && result.commands[3].tick == 400,
          "the ticks");
    check(result.commands[0].line == 2 && result.commands[1].line == 4 && result.commands[2].line == 6
              && result.commands[3].line == 7,
          "the line numbers count every line, also comments and empty ones");
    bool allMade = true;
    for (const TimedCommand& command : result.commands) {
        allMade = allMade && command.command != nullptr;
    }
    check(allMade, "every line got a command");
}

void testExtraSpaces() {
    const ParseResult result = parseText("  5    plant   Peashooter  1   2  \n");
    check(result.parsed && result.commands.size() == 1, "extra spaces between and around the words are fine");
}

void testEmptyReplay() {
    const ParseResult result = parseText("# nothing to do\n\n");
    check(result.parsed && result.commands.empty(), "a replay without actions: no commands (the level just runs)");
}

// The same tick twice is allowed (two actions in one tick).
void testSameTickTwice() {
    const ParseResult result = parseText("10 plant Sunflower 0 0\n10 plant Peashooter 1 0\n");
    check(result.parsed && result.commands.size() == 2, "two actions at the same tick");
}

// A cell outside the lawn is not malformed: the World says so when it is executed.
void testCellIsForTheWorld() {
    const ParseResult result = parseText("5 plant Peashooter 7 2\n6 shovel -1 0\n");
    check(result.parsed, "row 7 and row -1 parse fine (the World checks the cell)");
}

// The plant name must be known, but whether it is in the level is for the World.
void testPlantNotInLevelIsForTheWorld() {
    const ParseResult result = parseText("5 plant CherryBomb 2 2\n");
    check(result.parsed, "a known plant parses, even if the level doesn't have it");
}

// ERRORS ===========================================================================================

void testMalformedLines() {
    checkError("abc plant Peashooter 2 3\n", 1, "replay line 1: malformed line", "no tick");
    checkError("-5 plant Peashooter 2 3\n", 1, "replay line 1: malformed line", "negative tick");
    checkError("12abc plant Peashooter 2 3\n", 1, "replay line 1: malformed line", "tick 12abc");
    checkError("1.5 plant Peashooter 2 3\n", 1, "replay line 1: malformed line", "tick 1.5");
    checkError("5\n", 1, "replay line 1: malformed line", "only a tick");
    checkError("5 dance\n", 1, "replay line 1: malformed line", "unknown action");
    checkError("5 Plant Peashooter 2 3\n", 1, "replay line 1: malformed line", "Plant with a capital");
    checkError("5 plant Peashooter 2\n", 1, "replay line 1: malformed line", "plant: one argument short");
    checkError("5 plant Peashooter 2 3 4\n", 1, "replay line 1: malformed line", "plant: one argument too many");
    checkError("5 plant Peashooter two 3\n", 1, "replay line 1: malformed line", "plant: row is a word");
    checkError("5 shovel 2\n", 1, "replay line 1: malformed line", "shovel: one argument short");
    checkError("5 shovel 2 x\n", 1, "replay line 1: malformed line", "shovel: column is not a number");
    checkError("5 collect_sun\n", 1, "replay line 1: malformed line", "collect_sun without an id");
    checkError("5 collect_sun 7 8\n", 1, "replay line 1: malformed line", "collect_sun with two ids");
    checkError("5 collect_sun seven\n", 1, "replay line 1: malformed line", "collect_sun id is a word");
}

void testUnknownPlant() {
    checkError("5 plant Peashoter 2 3\n", 1, "replay line 1: unknown plant Peashoter", "a typo in the plant name");
}

void testDecreasingTick() {
    checkError("10 plant Sunflower 0 0\n# comment\n\n5 shovel 0 0\n", 4, "replay line 4: tick decreases",
               "tick 5 after tick 10 (on line 4)");
}

// The line number is the line in the file, comments and empty lines included.
void testErrorLineNumber() {
    checkError("# header\n\n0 plant Sunflower 0 0\n\n7 jump\n", 5, "replay line 5: malformed line",
               "the error is on line 5");
}

void testMissingFile() {
    bool replayError = false;
    std::string message;
    try {
        (void)ReplayParser::parse(std::string{"this/replay/does/not/exist.txt"});
    } catch (const ReplayError& error) {
        replayError = error.getLine() == 0;
        message = error.what();
    }
    check(replayError, "a missing file: a ReplayError for the file as a whole (line 0)");
    check(message == "replay: cannot open this/replay/does/not/exist.txt", "message: " + message);
}

void testReadsAFile() {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "pvz_replay_test.txt";
    {
        std::ofstream file{path};
        file << "0 plant Sunflower 0 0\n30 collect_sun 0\n";
    }
    try {
        const std::vector<TimedCommand> commands = ReplayParser::parse(path.string());
        check(commands.size() == 2, "a real file is read too");
    } catch (const std::exception& error) {
        check(false, std::string("reading a real replay file: ") + error.what());
    }
}

void testIsPvzError() {
    bool caught = false;
    try {
        std::istringstream input{"5 dance\n"};
        (void)ReplayParser::parse(input);
    } catch (const logic::PvzError&) {
        caught = true;
    }
    check(caught, "a ReplayError can be caught as a PvzError");
}

// THE COMMANDS DO WHAT THE LINE SAYS ===============================================================

void testCommandsChangeTheWorld() {
    TestWorld test;
    const ParseResult result = parseText("0 plant Peashooter 2 3\n0 shovel 2 3\n0 plant Sunflower 2 3\n");
    if (!result.parsed || result.commands.size() != 3) {
        check(false, "the commands parse");
        return;
    }
    result.commands[0].command->execute(test.world);
    check(test.world.getSeedBank().getSun() == 900, "plant Peashooter: 100 sun paid");
    result.commands[1].command->execute(test.world);
    result.commands[2].command->execute(test.world);
    check(test.world.getSeedBank().getSun() == 850, "shovel, then a Sunflower on the same cell: 50 more");
    check(test.setup.factory->plants.size() == 2, "two plants were made");
}

void testCollectSunCommand() {
    TestWorld test;
    test.world.spawnSun(logic::Vec2{0.0f, 0.0f}); // id 0
    test.world.update();
    const ParseResult result = parseText("1 collect_sun 0\n");
    if (!result.parsed || result.commands.size() != 1) {
        check(false, "collect_sun parses");
        return;
    }
    result.commands[0].command->execute(test.world);
    check(test.world.getSeedBank().getSun() == 1000 + test.setup.stats->sun.value, "collect_sun 0 adds its value");
}

// An action the World doesn't allow is an InvalidActionError when it is executed (the runner adds the line).
void testInvalidActionWhenExecuted() {
    TestWorld test;
    const ParseResult result = parseText("0 plant CherryBomb 2 3\n");
    bool invalid = false;
    try {
        result.commands.at(0).command->execute(test.world);
    } catch (const logic::InvalidActionError& error) {
        invalid = std::string(error.what()) == "CherryBomb is not available in this level";
    }
    check(invalid, "executing a plant that isn't in the level: InvalidActionError from the World");
}

} // namespace

int main() {
    try {
        testValidReplay();
        testExtraSpaces();
        testEmptyReplay();
        testSameTickTwice();
        testCellIsForTheWorld();
        testPlantNotInLevelIsForTheWorld();
        testMalformedLines();
        testUnknownPlant();
        testDecreasingTick();
        testErrorLineNumber();
        testMissingFile();
        testReadsAFile();
        testIsPvzError();
        testCommandsChangeTheWorld();
        testCollectSunCommand();
        testInvalidActionWhenExecuted();
    } catch (const std::exception& error) {
        check(false, std::string("unexpected exception: ") + error.what());
    }
    return tests::result();
}
