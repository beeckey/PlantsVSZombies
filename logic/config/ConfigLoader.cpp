#include "logic/config/ConfigLoader.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <optional>
#include <string>
#include "logic/errors/ConfigError.h"

namespace logic {

// HELPERS ============================================================================================
// Only used in this file (anonymous namespace), so nlohmann::json never shows up in a header.
// Each helper reads one key of a JSON object and throws a ConfigError with the file and the full
// key path ("plants.Sunflower.first_sun") when the key is missing or has the wrong type.
namespace {

    std::string joinPath(const std::string& parentPath, const std::string& key) {
        return parentPath.empty() ? key : parentPath + "." + key;
    }

    // The object under key (for example "plants", or "Sunflower" inside "plants").
    const nlohmann::json& readObject(const nlohmann::json& parent, const std::string& key,
                                     const std::string& file, const std::string& parentPath) {
        std::string path = joinPath(parentPath, key);
        if (!parent.contains(key)) { throw ConfigError(file, path, "missing"); }
        if (!parent.at(key).is_object()) { throw ConfigError(file, path, "must be an object"); }
        return parent.at(key);
    }

    // A whole number (health, cost, damage, ...).
    int readInt(const nlohmann::json& object, const std::string& key,
                const std::string& file, const std::string& parentPath) {
        std::string path = joinPath(parentPath, key);
        if (!object.contains(key)) { throw ConfigError(file, path, "missing"); }
        if (!object.at(key).is_number_integer()) { throw ConfigError(file, path, "must be a whole number"); }
        return object.at(key).get<int>();
    }

    // Any number (speeds, times, factors): 0.5 and 10 are both fine.
    float readFloat(const nlohmann::json& object, const std::string& key,
                    const std::string& file, const std::string& parentPath) {
        std::string path = joinPath(parentPath, key);
        if (!object.contains(key)) { throw ConfigError(file, path, "missing"); }
        if (!object.at(key).is_number()) { throw ConfigError(file, path, "must be a number"); }
        return object.at(key).get<float>();
    }

} // namespace
    Stats ConfigLoader::loadStats(std::string_view path) {
        Stats stats;

        //step 1: open file
        const std::string fileName{path};   // name for errors
        std::ifstream input{fileName};      // opened file (was: file)
        if (!input) {
            throw ConfigError(fileName, "", "cannot open file");
        }


        //step 2: parse
        nlohmann::json data;
        try {
            data = nlohmann::json::parse(input);
        } catch (const nlohmann::json::parse_error& error) {
            throw ConfigError(fileName, "", std::string("invalid JSON: ") + error.what());
        }

        // ZOMBIE =====================================================================================
        //step 3: loop through zombie shi
        for (const auto& [name, values] : readObject(data, "zombies", fileName, "").items()) {
            //step 3.1: name to type
            const std::string zombiePath = "zombies." + name;
            std::optional<ZombieType> type = zombieTypeFromName(name);
            if (!type) {
                throw ConfigError(fileName, zombiePath, "unknown zombie");
            }
            //step 3.2: make empty ZombieStats
            ZombieStats zombie;

            //step 3.3: read required fields
            zombie.health = readInt(values, "health", fileName, zombiePath);
            zombie.reward = readInt(values, "reward", fileName, zombiePath);
            zombie.biteDamage = readInt(values, "bite_damage", fileName, zombiePath);
            zombie.speed = cellsPerSecondToWorldPerTick(readFloat(values, "speed", fileName, zombiePath));
            zombie.biteInterval = secondsToTicks(readFloat(values, "bite_interval", fileName, zombiePath));

            //step 3.4: optional fields (still read with readInt, so a wrong type is an error)
            if (values.contains("armour")) {
                zombie.armour = readInt(values, "armour", fileName, zombiePath);
            }

            //step 3.5: zombie-specific fields (required for that type)
            switch (*type) {
                case ZombieType::PoleVaulting:
                    zombie.walkSpeed = cellsPerSecondToWorldPerTick(readFloat(values, "walk_speed", fileName, zombiePath));
                    break;
                case ZombieType::Newspaper:
                    zombie.angrySpeed = cellsPerSecondToWorldPerTick(readFloat(values, "angry_speed", fileName, zombiePath));
                    zombie.angryBiteInterval = secondsToTicks(readFloat(values, "angry_bite_interval", fileName, zombiePath));
                    break;
                case ZombieType::Basic:
                case ZombieType::Conehead:
                case ZombieType::Buckethead:
                    break;   // nothing extra
            }

            //step 3.6: place in map
            stats.zombies[*type] = zombie;
        }


        // PLANT ======================================================================================
        //step 4: loop through plant shi
        for (const auto& [name, values] : readObject(data, "plants", fileName, "").items()) {
            //step 4.1: name to type
            const std::string plantPath = "plants." + name;
            std::optional<PlantType> type = plantTypeFromName(name);
            if (!type) {
                throw ConfigError(fileName, plantPath, "unknown plant");
            }
            //step 4.2: make empty PlantStats
            PlantStats plant;

            //step 4.3: read required fields
            plant.health = readInt(values, "health", fileName, plantPath);
            plant.cost = readInt(values, "cost", fileName, plantPath);
            if (plant.cost < 0){throw ConfigError(fileName, plantPath + ".cost", "must not be negative");}
            plant.cooldown = secondsToTicks(readFloat(values, "cooldown", fileName, plantPath));

            //step 4.4: plant-specific fields (required for that type)
            switch (*type) {
                case PlantType::Sunflower:
                    plant.firstSun = secondsToTicks(readFloat(values, "first_sun", fileName, plantPath));
                    plant.sunInterval = secondsToTicks(readFloat(values, "sun_interval", fileName, plantPath));
                    break;
                case PlantType::Peashooter:
                    plant.fireInterval = secondsToTicks(readFloat(values, "fire_interval", fileName, plantPath));
                    plant.damage = readInt(values, "damage", fileName, plantPath);
                    break;
                case PlantType::SnowPea:
                    plant.fireInterval = secondsToTicks(readFloat(values, "fire_interval", fileName, plantPath));
                    plant.damage = readInt(values, "damage", fileName, plantPath);
                    plant.slowFactor = readFloat(values, "slow_factor", fileName, plantPath);
                    plant.slowDuration = secondsToTicks(readFloat(values, "slow_duration", fileName, plantPath));
                    break;
                case PlantType::PotatoMine:
                    plant.armTime = secondsToTicks(readFloat(values, "arm_time", fileName, plantPath));
                    break;
                case PlantType::CherryBomb:
                    plant.fuseTime = secondsToTicks(readFloat(values, "fuse_time", fileName, plantPath));
                    break;
                case PlantType::Torchwood:
                    plant.damageMultiplier = readFloat(values, "damage_multiplier", fileName, plantPath);
                    break;
                case PlantType::WallNut:
                    break;   // nothing extra
            }

            //step 4.5: place in map
            stats.plants[*type] = plant;
        }

        // PROJECTILE =================================================================================
        //step 5: one speed for every kind of pea (no types, so no loop)
        const nlohmann::json& projectile = readObject(data, "projectile", fileName, "");
        stats.projectile.speed = cellsPerSecondToWorldPerTick(readFloat(projectile, "speed", fileName, "projectile"));

        // SUN ========================================================================================
        //step 6: value, fall speed and lifetime
        const nlohmann::json& sun = readObject(data, "sun", fileName, "");
        stats.sun.fallSpeed = verticalCellsPerSecondToWorldPerTick(readFloat(sun, "fall_speed", fileName, "sun"));
        stats.sun.lifetime = secondsToTicks(readFloat(sun, "lifetime", fileName, "sun"));
        stats.sun.value = readInt(sun, "value", fileName, "sun");

        // LAWN MOWER =================================================================================
        //step 7: speed
        const nlohmann::json& lawnMower = readObject(data, "lawn_mower", fileName, "");
        stats.lawnMower.speed = cellsPerSecondToWorldPerTick(readFloat(lawnMower, "speed", fileName, "lawn_mower"));

        // EVERY TYPE PRESENT =========================================================================
        //step 8: every zombie and plant of the assignment must be in the file. The loops above only
        //        see what IS in the file, so check from the tables in Types.h what SHOULD be there.
        for (const ZombieName& entry : zombieNames) {
            if (!stats.zombies.contains(entry.type)) {
                throw ConfigError(fileName, "zombies." + std::string(entry.name), "missing");
            }
            std::string(entry.name);
        }

        for (const PlantName& entry : plantNames) {
            if (!stats.plants.contains(entry.type)) {
                throw ConfigError(fileName, "plants." + std::string(entry.name), "missing");
            }
            std::string(entry.name);
        }

        return stats;
    }


} // namespace logic
