#include "logic/score/HighscoreTable.h"
#include "logic/errors/ConfigError.h"
#include <algorithm>
#include <functional>
#include <string>
#include <charconv>
#include <fstream>

namespace logic {

HighscoreTable::HighscoreTable(std::string path) : path{std::move(path)}{
}

void HighscoreTable::load() {
    top.clear(); // start from the file, not from what was already in the table;
    std::ifstream file{path}; //open file
    if (!file.is_open()) {
        return;          // no file yet (first launch): the table stays empty
    }

    std::string text;
    int line = 0;
    while (std::getline(file, text)) {
        line++;
        if (text.empty()) {
            continue;
        }

        // the line -> a number, only when the WHOLE line is a number (like toInt in the ReplayParser)
        int score = 0;
        const char* begin = text.data();
        const char* end = text.data() + text.size();
        std::from_chars_result result = std::from_chars(begin, end, score);
        if (result.ec != std::errc{} or result.ptr != end) {
            throw ConfigError{path, "line " + std::to_string(line), "not a score"};
        }
        top.push_back(score);
    }

    std::sort(top.begin(), top.end(), std::greater<>{});
    if (top.size() > SIZE){top.resize(SIZE);}
}

void HighscoreTable::save() const {
    std::ofstream file{path};
    for (int score : top) {
        file << score << '\n';
    }
}

bool HighscoreTable::submit(int score) {
    std::size_t place = 0;
    while (place < top.size() and top[place] >= score){place++;}
    top.insert(top.begin() + place, score);
    if (top.size() > SIZE) {
        top.pop_back(); //6th falls out
    }
    return place < SIZE; //if it was between place 0-4, it's in
}

const std::vector<int>& HighscoreTable::getTop() const {
    return top;
}

} // namespace logic
