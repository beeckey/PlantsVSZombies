#ifndef PVZ_LOGIC_ERRORS_CONFIGERROR_H
#define PVZ_LOGIC_ERRORS_CONFIGERROR_H

#include <string>
#include "logic/errors/PvzError.h"

namespace logic {

// A configuration file that can't be used: missing, invalid JSON, a missing key, a wrong type,
// an unknown or missing identifier, a negative cost, ...
// The message says which file and which key, e.g. "config/stats.json: plants.Torchwood.cost: negative".
class ConfigError : public PvzError {
public:
    // key is the full path of the key ("plants.Torchwood.cost"), or empty if it is about the whole file.
    ConfigError(const std::string& file, const std::string& key, const std::string& reason)
     : PvzError(key.empty() ? file + ": " + reason
                            : file + ": " + key + ": " + reason),
       file(file),
       key(key) {}

    [[nodiscard]] const std::string& getFile() const {return file;}
    [[nodiscard]] const std::string& getKey() const {return key;}

private:
    std::string file;
    std::string key;
};

} // namespace logic

#endif // PVZ_LOGIC_ERRORS_CONFIGERROR_H
