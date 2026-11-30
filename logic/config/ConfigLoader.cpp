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

    const nlohmann::json& readArray(const nlohmann::json& parent, const std::string& key,
                                    const std::string& file, const std::string& parentPath) {
        std::string path = joinPath(parentPath, key);
        if (!parent.contains(key)) { throw ConfigError(file, path, "missing"); }
        if (!parent.at(key).is_array()) { throw ConfigError(file, path, "must be an array"); }
        return parent.at(key);
    }

    std::string readString(const nlohmann::json& object, const std::string& key,
                           const std::string& file, const std::string& parentPath) {
        std::string path = joinPath(parentPath, key);
        if (!object.contains(key)) { throw ConfigError(file, path, "missing"); }
        if (!object.at(key).is_string()) { throw ConfigError(file, path, "must be a string"); }
        return object.at(key).get<std::string>();
    }

    nlohmann::json readJsonFile(const std::string& fileName) {
        //step 1: open file
        std::ifstream input(fileName);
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
        return data;
    }

} // namespace
    Stats ConfigLoader::loadStats(std::string_view path) {
        Stats stats;

        //step 1+2: open and parse the file
        const std::string fileName{path};                  // name for errors
        const nlohmann::json data = readJsonFile(fileName);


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

        // SCORE ======================================================================================
        const nlohmann::json& score = readObject(data, "score", fileName, "");
        stats.score.sunCollected = readInt(score, "sun_collected", fileName, "score");
        stats.score.levelCleared = readInt(score, "level_cleared", fileName, "score");
        stats.score.lawnMowerTriggered = readInt(score, "lawn_mower_triggered", fileName, "score");
        stats.score.unusedLawnMower = readInt(score, "unused_lawn_mower", fileName, "score");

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

    LevelConfig ConfigLoader::loadLevel(std::string_view path) {
        // FILE =======================================================================================
        //step 1: open and parse the file
        const std::string fileName{path};                  // name for errors
        const nlohmann::json data = readJsonFile(fileName);
        LevelConfig level;                                 // filled in step by step, returned at the end

        // SUN ========================================================================================
        //step 2: starting sun and sky sun interval (seconds -> ticks), neither may be negative
        level.startingSun = readInt(data, "starting_sun", fileName, "");
        level.skySunInterval = secondsToTicks(readFloat(data, "sky_sun_interval", fileName, ""));

        if (level.startingSun < 0){throw ConfigError(fileName, "starting_sun", "must not be negative");}
        if (level.skySunInterval < 0){throw ConfigError(fileName, "sky_sun_interval", "must not be negative");}

        // PLANTS =====================================================================================
        //step 3: the available plants, in the order of the seed packets. i is only there for the
        //        error path ("plants[1]: unknown plant"), so the error says WHICH plant is wrong.
        const nlohmann::json& plants = readArray(data, "plants", fileName, "");
        for (std::size_t i = 0; i < plants.size(); ++i) {
            const std::string plantPath = "plants[" + std::to_string(i) + "]";
            if (!plants[i].is_string()) {throw ConfigError(fileName, plantPath,  "must be a string");}

            std::optional<PlantType> type = plantTypeFromName(plants[i].get<std::string>());
            if (!type) { throw ConfigError(fileName, plantPath, "unknown plant"); }
            level.availablePlants.push_back(*type);
        }

        // WAVES ======================================================================================
        //step 4: every wave: its time, then its zombies (step 5). A level has waves, a wave has zombies,
        //        so there are two loops, one inside the other.
        const nlohmann::json& waves = readArray(data, "waves", fileName, "");
        for (std::size_t i = 0; i < waves.size(); ++i){
            const std::string wavePath = "waves[" + std::to_string(i) + "]";
            Wave wave;

            //step 4.1: time (seconds -> ticks), not before the previous wave (= the last one added so far)
            wave.time = secondsToTicks(readFloat(waves[i], "time", fileName, wavePath));

            if (!level.waves.empty() && wave.time < level.waves.back().time) {
                throw ConfigError(fileName, wavePath + ".time", "must not decrease");
            }

            // ZOMBIES OF THIS WAVE ===================================================================
            //step 5: every zombie of the wave: its type and its lane
            const nlohmann::json& zombies = readArray(waves[i], "zombies", fileName, wavePath);
            for (std::size_t j = 0; j < zombies.size(); ++j) {
                const std::string zombiePath = wavePath + ".zombies[" + std::to_string(j) + "]";
                ZombieSpawn spawn;

                //step 5.1: type: a known zombie name
                std::optional<ZombieType> type = zombieTypeFromName(readString(zombies[j], "type", fileName, zombiePath));
                if (!type) { throw ConfigError(fileName, zombiePath + ".type", "unknown zombie"); }
                spawn.type = *type;


                //step 5.2: lane: a whole number 0-4, or the text "random" (then the lane stays empty and the
                //          World picks one with Random). Checked by hand: readInt/readString accept only one type.
                const std::string lanePath = zombiePath + ".lane";
                if (!zombies[j].contains("lane")) { throw ConfigError(fileName, lanePath, "missing"); }
                const nlohmann::json& lane = zombies[j].at("lane");
                if (lane.is_string() && lane.get<std::string>() == "random") {
                    // nothing to do: spawn.lane stays empty = random
                } else if (lane.is_number_integer() && lane.get<int>() >= 0 && lane.get<int>() < ROWS) {
                    spawn.lane = lane.get<int>();
                } else {
                    throw ConfigError(fileName, lanePath, "must be 0-4 or \"random\"");
                }

                wave.zombies.push_back(spawn);
            }
            level.waves.push_back(wave);
        }


        return level;
    }


}// namespace logic
