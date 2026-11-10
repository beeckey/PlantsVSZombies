#ifndef PVZ_LOGIC_CONFIG_STATS_H
#define PVZ_LOGIC_CONFIG_STATS_H
#include <map>
#include "logic/core/Types.h"

namespace logic {

    struct ZombieStats {
        int health = 0;
        int armour = 0;
        float speed = 0.0f;
        int biteDamage = 0;
        int biteInterval = 0;
        int reward = 0;
    };


    struct Stats {
        std::map<ZombieType, ZombieStats> zombies;

    };
} // namespace logic

#endif // PVZ_LOGIC_CONFIG_STATS_H
