#ifndef PVZ_LOGIC_CONFIG_LEVELCONFIG_H
#define PVZ_LOGIC_CONFIG_LEVELCONFIG_H

#include "logic/core/Types.h"

#include <optional>
#include <vector>

namespace logic {

// One zombie of a wave: which kind, and in which lane. No lane means "random": the World picks one with Random.
struct ZombieSpawn {
    ZombieType type = ZombieType::Basic;
    std::optional<int> lane;
};

// One wave: the tick at which all its zombies enter the lawn, and which zombies.
struct Wave {
    int time = 0;
    std::vector<ZombieSpawn> zombies;
};

// Everything in one level file, already converted (seconds -> ticks), like Stats.
struct LevelConfig {
    int startingSun = 0;
    int skySunInterval = 0;
    std::vector<PlantType> availablePlants;
    std::vector<Wave> waves;
};

} // namespace logic

#endif // PVZ_LOGIC_CONFIG_LEVELCONFIG_H
