#ifndef PVZ_LOGIC_ERRORS_PVZERROR_H
#define PVZ_LOGIC_ERRORS_PVZERROR_H

#include <stdexcept>
#include <string>

namespace logic {

// Base class of all errors of this game, so the GUI can catch them all at once (ErrorState).
// Derives from std::runtime_error, so what() gives the message.
class PvzError : public std::runtime_error {
public:
    explicit PvzError(const std::string& message) : std::runtime_error(message) {}

};

} // namespace logic

#endif // PVZ_LOGIC_ERRORS_PVZERROR_H
