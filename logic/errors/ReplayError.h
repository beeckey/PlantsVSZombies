#ifndef PVZ_LOGIC_ERRORS_REPLAYERROR_H
#define PVZ_LOGIC_ERRORS_REPLAYERROR_H

#include "logic/errors/PvzError.h"

#include <string>

namespace logic {

// A replay that can't be played: a file that can't be opened, a malformed line, a decreasing tick,
// an unknown plant, or an action the game doesn't allow (then the reason of the InvalidActionError).
// The message is exactly what the headless executable prints to stderr: "replay line 4: not enough sun
// for Peashooter". Line 0 means the file as a whole ("replay: cannot open replays/x.txt").
class ReplayError : public PvzError {
public:
    ReplayError(int line, const std::string& reason)
        : PvzError(line == 0 ? "replay: " + reason
                             : "replay line " + std::to_string(line) + ": " + reason),
          line(line) {}

    [[nodiscard]] int getLine() const { return line; }

private:
    int line = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_ERRORS_REPLAYERROR_H
