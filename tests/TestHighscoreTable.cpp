#include "logic/errors/ConfigError.h"
#include "logic/score/HighscoreTable.h"
#include "tests/TestHelpers.h"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using logic::HighscoreTable;
using tests::check;

namespace {

// A fresh path in the temp folder (the file is removed first, so every test starts without a file).
std::string freshPath(const std::string& name) {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / name;
    std::filesystem::remove(path);
    return path.string();
}

void writeFile(const std::string& path, const std::string& content) {
    std::ofstream file{path};
    file << content;
}

std::string readFile(const std::string& path) {
    std::ifstream file{path};
    std::stringstream content;
    content << file.rdbuf();
    return content.str();
}

// SUBMIT ===========================================================================================

void testEmptyAtStart() {
    const HighscoreTable table{freshPath("pvz_hs_empty.txt")};
    check(table.getTop().empty(), "a new table is empty");
}

void testSortedHighestFirst() {
    HighscoreTable table{freshPath("pvz_hs_sorted.txt")};
    for (int score : {300, 1000, 50, 700}) {
        (void)table.submit(score);
    }
    check(table.getTop() == std::vector<int>{1000, 700, 300, 50}, "highest first");
}

void testOnlyTheBestFive() {
    HighscoreTable table{freshPath("pvz_hs_five.txt")};
    for (int score : {100, 200, 300, 400, 500}) {
        check(table.submit(score), "fewer than 5: every score enters (" + std::to_string(score) + ")");
    }
    check(!table.submit(50), "a sixth score lower than all 5: doesn't enter");
    check(table.getTop() == std::vector<int>{500, 400, 300, 200, 100}, "the table is unchanged");
    check(table.submit(250), "a score between them enters");
    check(table.getTop() == std::vector<int>{500, 400, 300, 250, 200}, "and the lowest (100) falls out");
    check(table.getTop().size() == HighscoreTable::SIZE, "never more than 5");
}

// An equal score comes after the one that was already there; equal to the lowest of a full table: doesn't enter.
void testEqualScores() {
    HighscoreTable table{freshPath("pvz_hs_equal.txt")};
    for (int score : {500, 400, 300, 200, 100}) {
        (void)table.submit(score);
    }
    check(!table.submit(100), "equal to the lowest of a full table: doesn't enter (the older one stays)");
    check(table.submit(300), "equal to one in the middle: enters");
    check(table.getTop() == std::vector<int>{500, 400, 300, 300, 200}, "after the 300 that was already there");
}

void testNegativeScore() {
    HighscoreTable table{freshPath("pvz_hs_negative.txt")};
    check(table.submit(-500), "a negative score (lost with mowers) can enter an empty table");
    (void)table.submit(200);
    check(table.getTop() == std::vector<int>{200, -500}, "and is sorted below a positive one");
}

// THE FILE =========================================================================================

void testMissingFileIsEmpty() {
    HighscoreTable table{freshPath("pvz_hs_missing.txt")};
    bool threw = false;
    try {
        table.load();
    } catch (...) {
        threw = true;
    }
    check(!threw && table.getTop().empty(), "no file yet (first launch): no error, an empty table");
}

void testSaveAndLoad() {
    const std::string path = freshPath("pvz_hs_roundtrip.txt");
    HighscoreTable first{path};
    for (int score : {3165, 640, 4250}) {
        (void)first.submit(score);
    }
    first.save();
    check(readFile(path) == "4250\n3165\n640\n", "the file: one score per line, highest first (got '" + readFile(path) + "')");

    HighscoreTable second{path};
    second.load();
    check(second.getTop() == std::vector<int>{4250, 3165, 640}, "loading it again gives the same table");
}

// A file edited by hand: unsorted, too many, empty lines. It is sorted and cut to 5.
void testLoadSortsAndCuts() {
    const std::string path = freshPath("pvz_hs_edited.txt");
    writeFile(path, "10\n\n70\n30\n90\n50\n-20\n80\n");
    HighscoreTable table{path};
    table.load();
    check(table.getTop() == std::vector<int>{90, 80, 70, 50, 30}, "unsorted and 7 scores: sorted, best 5 kept");
}

// load() twice must not give every score twice.
void testLoadTwice() {
    const std::string path = freshPath("pvz_hs_twice.txt");
    writeFile(path, "300\n200\n");
    HighscoreTable table{path};
    table.load();
    table.load();
    check(table.getTop() == std::vector<int>{300, 200}, "loading twice: still 300, 200 (not every score twice)");
}

void testBrokenFile() {
    const std::string path = freshPath("pvz_hs_broken.txt");
    writeFile(path, "500\n400\nlots\n100\n");
    HighscoreTable table{path};
    bool configError = false;
    std::string key;
    try {
        table.load();
    } catch (const logic::ConfigError& error) {
        configError = true;
        key = error.getKey();
    }
    check(configError, "a line that isn't a number: ConfigError");
    check(key == "line 3", "on line 3 (got '" + key + "')");

    writeFile(path, "12ab\n");
    bool partly = false;
    try {
        HighscoreTable other{path};
        other.load();
    } catch (const logic::ConfigError&) {
        partly = true;
    }
    check(partly, "'12ab' is not a score either");
}

} // namespace

int main() {
    testEmptyAtStart();
    testSortedHighestFirst();
    testOnlyTheBestFive();
    testEqualScores();
    testNegativeScore();
    testMissingFileIsEmpty();
    testSaveAndLoad();
    testLoadSortsAndCuts();
    testLoadTwice();
    testBrokenFile();
    return tests::result();
}
