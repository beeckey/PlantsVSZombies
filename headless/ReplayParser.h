#ifndef PVZ_HEADLESS_REPLAYPARSER_H
#define PVZ_HEADLESS_REPLAYPARSER_H

#include "logic/commands/Command.h"

#include <istream>
#include <memory>
#include <string>
#include <vector>

namespace headless {

// One line of a replay: at which tick, the action, and the line number (for the error message).
struct TimedCommand {
    int tick = 0;
    int line = 0;
    std::unique_ptr<logic::Command> command;
};

// Reads a replay file into commands. It only checks the FORM of every line (a malformed line, a decreasing
// tick, an unknown plant name): whether an action is allowed is up to the World when it is executed.
// Every problem is a logic::ReplayError with the line number.
class ReplayParser {
public:
    // Throws a ReplayError (line 0) when the file can't be opened.
    [[nodiscard]] static std::vector<TimedCommand> parse(const std::string& path);
    // The same, from any stream (the tests use a string, so they need no file).
    [[nodiscard]] static std::vector<TimedCommand> parse(std::istream& input);

private:
    // One line that isn't empty or a comment: "<tick> <action> <arguments...>".
    [[nodiscard]] static TimedCommand parseLine(const std::string& text, int line);
};

} // namespace headless

#endif // PVZ_HEADLESS_REPLAYPARSER_H
