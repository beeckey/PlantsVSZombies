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


    // Every plant uses only the fields it needs; the others stay 0.
    // Times are in ticks (converted by ConfigLoader).
    struct PlantStats {
        // all plants
        int cost = 0;
        int cooldown = 0;
        int health = 0;
        // Sunflower
        int firstSun = 0;
        int sunInterval = 0;
        // Peashooter, SnowPea
        int damage = 0;
        int fireInterval = 0;
        // SnowPea
        float slowFactor = 1.0f;
        int slowDuration = 0;
        // PotatoMine
        int armTime = 0;
        // CherryBomb
        int fuseTime = 0;
        // Torchwood
        float damageMultiplier = 1.0f;
    };


    struct Stats {
        std::map<ZombieType, ZombieStats> zombies;
        std::map<PlantType, PlantStats> plants;

    };
} // namespace logic

#endif // PVZ_LOGIC_CONFIG_STATS_H
