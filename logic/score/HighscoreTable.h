#ifndef PVZ_LOGIC_SCORE_HIGHSCORETABLE_H
#define PVZ_LOGIC_SCORE_HIGHSCORETABLE_H

#include <cstddef>
#include <string>
#include <vector>

namespace logic {

// The scoreboard: the top 5 scores, highest first, kept in a file so they survive closing the game.
// Separate from Score (which only counts the points of one game): one class, one job.
// Only the GUI uses it; the headless executable never writes the file.
// The file is plain text, one score per line, highest first.
class HighscoreTable {
public:
    static constexpr std::size_t SIZE = 5;

    explicit HighscoreTable(std::string path);

    // Reads the file. No file yet (the first launch) is not an error: the table stays empty.
    // A line that isn't a whole number is a ConfigError (the file and "line <n>").
    void load();
    // Writes the table to the file (overwrites it).
    void save() const;

    // A finished game (won or lost). It goes into the table when it is better than the lowest of the 5,
    // or when there are fewer than 5. An equal score comes after the scores that were already there.
    // Returns true when it entered the table.
    bool submit(int score);

    // Highest first, at most SIZE.
    [[nodiscard]] const std::vector<int>& getTop() const;

private:
    std::string path;
    std::vector<int> top;
};

} // namespace logic

#endif // PVZ_LOGIC_SCORE_HIGHSCORETABLE_H
