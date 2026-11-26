#ifndef PVZ_LOGIC_CONFIG_CONFIGLOADER_H
#define PVZ_LOGIC_CONFIG_CONFIGLOADER_H
#include "logic/config/LevelConfig.h"
#include "logic/config/Stats.h"
#include <string_view>

namespace logic {


class ConfigLoader {
public:
    static Stats loadStats(std::string_view path);
    // Reads a level file (starting sun, sky sun, plants, waves); throws a ConfigError when something is wrong.
    static LevelConfig loadLevel(std::string_view path);

};

} // namespace logic

#endif // PVZ_LOGIC_CONFIG_CONFIGLOADER_H
