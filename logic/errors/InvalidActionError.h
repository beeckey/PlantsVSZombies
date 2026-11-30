#ifndef PVZ_LOGIC_ERRORS_INVALIDACTIONERROR_H
#define PVZ_LOGIC_ERRORS_INVALIDACTIONERROR_H

#include "logic/errors/PvzError.h"

#include <string>

namespace logic {

// An action of the player that the game doesn't allow: a plant that isn't in the level, a cell outside
// the lawn or already taken, a packet that is recharging, not enough sun, shoveling an empty cell,
// collecting a sun that doesn't exist (anymore). The message is the reason, e.g. "not enough sun for
// Peashooter"; the replay adds the line number in front of it.
class InvalidActionError : public PvzError {
public:
    explicit InvalidActionError(const std::string& reason) : PvzError(reason) {}
};

} // namespace logic

#endif // PVZ_LOGIC_ERRORS_INVALIDACTIONERROR_H
