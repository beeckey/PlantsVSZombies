#ifndef PVZ_LOGIC_CONFIG_STATS_H
#define PVZ_LOGIC_CONFIG_STATS_H
#include <map>
#include "logic/core/Types.h"

namespace logic {

    // Speeds are in world units per tick, times in ticks (converted by ConfigLoader).
    struct ZombieStats {
        // all zombies
        int health = 0;
        int armour = 0;
        float speed = 0.0f;
        int biteDamage = 0;
        int biteInterval = 0;
        int reward = 0;
        // PoleVaulting (speed is the running speed with the pole, walkSpeed applies after the vault)
        float walkSpeed = 0.0f;
        // Newspaper (once the newspaper is destroyed)
        float angrySpeed = 0.0f;
        int angryBiteInterval = 0;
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

    struct ProjectileStats {
        float speed = 0.0f;
    };

    struct SunStats {
        int value = 0;
        int lifetime = 0;
        float fallSpeed = 0.0f;
    };

    struct LawnMowerStats {
        float speed = 0.0f;
    };


    // The "score" section: points per event (lawnMowerTriggered is negative in the config: a penalty).
    struct ScoreStats {
        int sunCollected = 0;
        int levelCleared = 0;
        int lawnMowerTriggered = 0;
        int unusedLawnMower = 0;
    };

    struct Stats {
        std::map<ZombieType, ZombieStats> zombies;
        std::map<PlantType, PlantStats> plants;
        ProjectileStats projectile;
        SunStats sun;
        LawnMowerStats lawnMower;
        ScoreStats score;

    };
} // namespace logic

#endif // PVZ_LOGIC_CONFIG_STATS_H
