#include "headless/ReplayParser.h"
#include "logic/commands/CollectSunCommand.h"
#include "logic/commands/PlantCommand.h"
#include "logic/commands/ShovelCommand.h"
#include "logic/errors/ReplayError.h"

#include <charconv>
#include <fstream>
#include <optional>
#include <sstream>

namespace headless {

namespace {

// The words of a line, without the spaces between them. A line of only spaces gives no words.
std::vector<std::string> splitWords(const std::string& text) {
    std::istringstream stream{text}; //act as if text is a file
    std::vector<std::string> words;
    std::string word;
    while (stream >> word) { words.push_back(word); } // >> skips spaces and reads one word
    return words;
}

// The word as a whole number, only when the WHOLE word is one ("12" yes, "12abc", "1.5" and "abc" no).
std::optional<int> toInt(const std::string& word) {
        int value = 0;
        const char* begin = word.data();
        const char* end = word.data() + word.size();

        std::from_chars_result result = std::from_chars(begin, end, value);

        if (result.ec != std::errc{}) { return std::nullopt; } //std::errc{} means no fault
        if (result.ptr != end) { return std::nullopt; } //result.ptr says where it stopped
        return value;
    }

} // namespace

std::vector<TimedCommand> ReplayParser::parse(const std::string& path) {
    std::ifstream file{path}; //open file
    if (!file.is_open()) {
        throw logic::ReplayError{0, "cannot open " + path};
    }
    return parse(file); //other parse does real work
}

std::vector<TimedCommand> ReplayParser::parse(std::istream& input) {
    std::vector<TimedCommand> commands;
    std::string text;
    int line = 0;
    while (std::getline(input, text)) {
        line++;
        std::vector<std::string> words = splitWords(text);
        if (words.empty() or words[0][0] == '#') {
            continue;
        }
        TimedCommand command = parseLine(text, line);
        if (!commands.empty() and command.tick < commands.back().tick) {
            throw logic::ReplayError{line, "tick decreases"};
        }
        commands.push_back(std::move(command));
    }
    return commands;
}

TimedCommand ReplayParser::parseLine(const std::string& text, int line) {
    std::vector<std::string> words = splitWords(text);
    if (words.size() < 2){throw logic::ReplayError{line, "malformed line"};}

    std::optional<int> tick = toInt(words[0]); //"120" -> 120
    if (!tick or *tick < 0) {throw logic::ReplayError{line, "malformed line"};}

    TimedCommand result;
    result.tick = *tick;
    result.line = line;

    const std::string& action = words[1]; //"plant"
    if (action == "plant" and words.size() == 5) {
        std::optional<logic::PlantType> type = logic::plantTypeFromName(words[2]);   // "Peashooter" -> PlantType::Peashooter
        if (!type) { throw logic::ReplayError{line, "unknown plant " + words[2]}; }

        std::optional<int> row = toInt(words[3]); // "2" -> 2
        std::optional<int> column = toInt(words[4]); // "3" -> 3
        if (!row or !column) { throw logic::ReplayError{line, "malformed line"}; }

        result.command = std::make_unique<logic::PlantCommand>(*type, logic::Cell{*row, *column});
    }
    else if (action == "shovel" and words.size() == 4) {
        std::optional<int> row = toInt(words[2]);          // "2" -> 2
        std::optional<int> column = toInt(words[3]);       // "3" -> 3
        if (!row or !column) { throw logic::ReplayError{line, "malformed line"}; }

        result.command = std::make_unique<logic::ShovelCommand>(logic::Cell{*row, *column});
    }
    else if (action == "collect_sun" and words.size() == 3) {
        std::optional<int> id = toInt(words[2]);           // "7" -> 7
        if (!id) { throw logic::ReplayError{line, "malformed line"}; }

        result.command = std::make_unique<logic::CollectSunCommand>(*id);
    }
    else {
        throw logic::ReplayError{line, "malformed line"};   // unknown action, or wrong amount of words
    }
    return result;
}

} // namespace headless
