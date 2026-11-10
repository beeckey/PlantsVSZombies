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

            //step 3.5: place in map
            stats.zombies[*type] = zombie;
        }

        return stats;
    }


} // namespace logic
