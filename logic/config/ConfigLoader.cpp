#include "logic/config/ConfigLoader.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>

namespace logic {
    Stats ConfigLoader::loadStats(std::string_view path) {
        Stats stats;

        //step 1: open file
        std::ifstream file{std::string(path)};
        if (!file) {
            throw std::runtime_error("Cannot open " + std::string(path));
        }

        //step 2: parse
        nlohmann::json data = nlohmann::json::parse(file);

        // ZOMBIE =====================================================================================
        //step 3: loop through zombie shi
        for (const auto& [name, values] : data.at("zombies").items()) {
            //step 3.1: name to type
            std::optional<ZombieType> type = zombieTypeFromName(name);
            if (!type) {
                throw std::runtime_error("Unknown zombie: " + name);
            }
            //step 3.2: make empty ZombieStats
            ZombieStats zombie;

            //step 3.3: read required fields
            zombie.health = values.at("health").get<int>();
            zombie.reward = values.at("reward").get<int>();
            zombie.biteDamage = values.at("bite_damage").get<int>();
            zombie.speed = cellsPerSecondToWorldPerTick(values.at("speed").get<float>());
            zombie.biteInterval = secondsToTicks(values.at("bite_interval").get<float>());

            //step 3.4: optional fields
            if (values.contains("armour")) {
                zombie.armour = values.at("armour").get<int>();
            }

            //step 3.5: zombie-specific fields (required for that type)
            switch (*type) {
                case ZombieType::PoleVaulting:
                    zombie.walkSpeed = cellsPerSecondToWorldPerTick(values.at("walk_speed").get<float>());
                    break;
                case ZombieType::Newspaper:
                    zombie.angrySpeed = cellsPerSecondToWorldPerTick(values.at("angry_speed").get<float>());
                    zombie.angryBiteInterval = secondsToTicks(values.at("angry_bite_interval").get<float>());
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
        for (const auto& [name, values] : data.at("plants").items()) {
            //step 4.1: name to type
            std::optional<PlantType> type = plantTypeFromName(name);
            if (!type) {
                throw std::runtime_error("Unknown plant: " + name);
            }
            //step 4.2: make empty PlantStats
            PlantStats plant;

            //step 4.3: read required fields
            plant.health = values.at("health").get<int>();
            plant.cost = values.at("cost").get<int>();
            plant.cooldown = secondsToTicks(values.at("cooldown").get<float>());

            //step 4.4: plant-specific fields (required for that type)
            switch (*type) {
                case PlantType::Sunflower:
                    plant.firstSun = secondsToTicks(values.at("first_sun").get<float>());
                    plant.sunInterval = secondsToTicks(values.at("sun_interval").get<float>());
                    break;
                case PlantType::Peashooter:
                    plant.fireInterval = secondsToTicks(values.at("fire_interval").get<float>());
                    plant.damage = values.at("damage").get<int>();
                    break;
                case PlantType::SnowPea:
                    plant.fireInterval = secondsToTicks(values.at("fire_interval").get<float>());
                    plant.damage = values.at("damage").get<int>();
                    plant.slowFactor = values.at("slow_factor").get<float>();
                    plant.slowDuration = secondsToTicks(values.at("slow_duration").get<float>());
                    break;
                case PlantType::PotatoMine:
                    plant.armTime = secondsToTicks(values.at("arm_time").get<float>());
                    break;
                case PlantType::CherryBomb:
                    plant.fuseTime = secondsToTicks(values.at("fuse_time").get<float>());
                    break;
                case PlantType::Torchwood:
                    plant.damageMultiplier = values.at("damage_multiplier").get<float>();
                    break;
                case PlantType::WallNut:
                    break;   // nothing extra
            }

            //step 4.5: place in map
            stats.plants[*type] = plant;
        }

        // PROJECTILE =================================================================================
        //step 5: one speed for every kind of pea (no types, so no loop)
        stats.projectile.speed = cellsPerSecondToWorldPerTick(data.at("projectile").at("speed").get<float>());

        // SUN ========================================================================================
        //step 6: value, fall speed and lifetime
        stats.sun.value = data.at("sun").at("value").get<int>();
        stats.sun.fallSpeed = cellsPerSecondToWorldPerTick(data.at("sun").at("fall_speed").get<float>());
        stats.sun.lifetime = secondsToTicks(data.at("sun").at("lifetime").get<float>());

        // LAWN MOWER =================================================================================
        //step 7: speed
        stats.lawnMower.speed = cellsPerSecondToWorldPerTick(data.at("lawn_mower").at("speed").get<float>());
        return stats;
    }


} // namespace logic
