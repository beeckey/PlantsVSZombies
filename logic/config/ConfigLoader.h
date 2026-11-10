#ifndef PVZ_LOGIC_CONFIG_CONFIGLOADER_H
#define PVZ_LOGIC_CONFIG_CONFIGLOADER_H
#include "logic/config/Stats.h"
#include <string_view>

namespace logic {


class ConfigLoader {
public:
    static Stats loadStats(std::string_view path);

};

} // namespace logic

#endif // PVZ_LOGIC_CONFIG_CONFIGLOADER_H
