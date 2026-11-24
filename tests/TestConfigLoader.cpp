#include "logic/config/ConfigLoader.h"
#include "logic/core/Types.h"
#include "tests/TestHelpers.h"

#include <exception>
#include <filesystem>
#include <fstream>
#include <string>

using logic::ConfigLoader;
using logic::PlantType;
using logic::Stats;
using logic::ZombieType;
using tests::almostEqual;
using tests::check;

namespace {

// Writes a temporary JSON file for one test and returns its path.
std::string writeTempFile(const std::string& name, const std::string& content) {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / name;
    std::ofstream file{path};
    file << content;
    return path.string();
}

// True if loading the file throws an exception.
bool loadingFails(const std::string& path) {
    try {
        ConfigLoader::loadStats(path);
    } catch (const std::exception&) {
        return true;
    }
    return false;
}

// A valid zombies section, so the plant tests only fail because of the plants.
const std::string validZombies = R"("zombies": {
    "Basic": { "health": 270, "speed": 0.2, "bite_damage": 50, "bite_interval": 0.5, "reward": 100 } })";

// Valid projectile, sun and lawn_mower sections: a file that should load needs these too.
const std::string validSingleSections = R"("projectile": { "speed": 5.0 },
    "sun": { "value": 25, "lifetime": 10.0, "fall_speed": 0.5 },
    "lawn_mower": { "speed": 4.0 })";

// The real config/stats.json; ctest runs this test from the project root.
void testRealStatsFile() {
    Stats stats;
    try {
        stats = ConfigLoader::loadStats("config/stats.json");
    } catch (const std::exception& error) {
        check(false, std::string("loading config/stats.json: ") + error.what());
        return;
    }

    check(stats.zombies.size() == 5, "5 zombies");

    const logic::ZombieStats& basic = stats.zombies.at(ZombieType::Basic);
    check(basic.health == 270, "Basic health");
    check(basic.armour == 0, "Basic has no armour");
    check(basic.biteDamage == 50, "Basic bite damage");
    check(basic.reward == 100, "Basic reward");

    // Converted while loading: 0.2 cells/s and 0.5 s.
    check(almostEqual(basic.speed, logic::cellsPerSecondToWorldPerTick(0.2f), 0.0000001f), "Basic speed converted");
    check(basic.biteInterval == 30, "Basic bite interval converted to ticks");

    check(stats.zombies.at(ZombieType::Conehead).armour == 370, "Conehead armour");
    check(stats.zombies.at(ZombieType::Buckethead).armour == 1100, "Buckethead armour");
    check(stats.zombies.at(ZombieType::Newspaper).armour == 150, "Newspaper armour");
    check(stats.zombies.at(ZombieType::PoleVaulting).health == 500, "PoleVaulting health");

    // Zombie-specific fields, converted like speed and bite_interval.
    const logic::ZombieStats& vaulter = stats.zombies.at(ZombieType::PoleVaulting);
    check(almostEqual(vaulter.speed, logic::cellsPerSecondToWorldPerTick(0.4f), 0.0000001f), "PoleVaulting runs at 0.4");
    check(almostEqual(vaulter.walkSpeed, logic::cellsPerSecondToWorldPerTick(0.2f), 0.0000001f), "PoleVaulting walk speed");

    const logic::ZombieStats& newspaper = stats.zombies.at(ZombieType::Newspaper);
    check(almostEqual(newspaper.angrySpeed, logic::cellsPerSecondToWorldPerTick(0.45f), 0.0000001f), "Newspaper angry speed");
    check(newspaper.angryBiteInterval == 15, "Newspaper angry bite interval: 0.25 s = 15 ticks");

    // The other zombies don't get those fields.
    check(basic.walkSpeed == 0.0f, "Basic has no walk speed");
    check(basic.angryBiteInterval == 0, "Basic has no angry bite interval");
}

// The plants of the real config/stats.json, with the times converted to ticks.
void testRealPlants() {
    Stats stats;
    try {
        stats = ConfigLoader::loadStats("config/stats.json");
    } catch (const std::exception& error) {
        check(false, std::string("loading config/stats.json: ") + error.what());
        return;
    }

    check(stats.plants.size() == 7, "7 plants");

    // Fields every plant has: 7.5 s cooldown = 450 ticks.
    const logic::PlantStats& peashooter = stats.plants.at(PlantType::Peashooter);
    check(peashooter.cost == 100, "Peashooter cost");
    check(peashooter.cooldown == 450, "Peashooter cooldown converted to ticks");
    check(peashooter.health == 300, "Peashooter health");
    check(peashooter.damage == 20, "Peashooter damage");
    check(peashooter.fireInterval == 90, "Peashooter fire interval: 1.5 s = 90 ticks");

    const logic::PlantStats& sunflower = stats.plants.at(PlantType::Sunflower);
    check(sunflower.firstSun == 420, "Sunflower first sun: 7 s = 420 ticks");
    check(sunflower.sunInterval == 1440, "Sunflower sun interval: 24 s = 1440 ticks");

    const logic::PlantStats& snowPea = stats.plants.at(PlantType::SnowPea);
    check(almostEqual(snowPea.slowFactor, 0.5f), "SnowPea slow factor not converted");
    check(snowPea.slowDuration == 600, "SnowPea slow duration: 10 s = 600 ticks");
    check(snowPea.fireInterval == 90, "SnowPea fire interval");

    check(stats.plants.at(PlantType::WallNut).health == 4000, "WallNut health");
    check(stats.plants.at(PlantType::WallNut).cooldown == 1800, "WallNut cooldown: 30 s = 1800 ticks");
    check(stats.plants.at(PlantType::PotatoMine).armTime == 900, "PotatoMine arm time: 15 s = 900 ticks");
    check(stats.plants.at(PlantType::CherryBomb).fuseTime == 72, "CherryBomb fuse time: 1.2 s = 72 ticks");
    check(almostEqual(stats.plants.at(PlantType::Torchwood).damageMultiplier, 2.0f), "Torchwood multiplier");

    // A plant only gets its own fields; the others keep their default.
    check(stats.plants.at(PlantType::WallNut).damage == 0, "WallNut has no damage");
    check(peashooter.armTime == 0, "Peashooter has no arm time");
}

void testMissingFile() {
    check(loadingFails("this/file/does/not/exist.json"), "missing file");
}

void testUnknownZombie() {
    const std::string path = writeTempFile("pvz_unknown_zombie.json", R"({ "zombies": {
        "Basik": { "health": 270, "speed": 0.2, "bite_damage": 50, "bite_interval": 0.5, "reward": 100 } } })");
    check(loadingFails(path), "unknown zombie name");
}

void testMissingKey() {
    const std::string path = writeTempFile("pvz_missing_key.json", R"({ "zombies": {
        "Basic": { "speed": 0.2, "bite_damage": 50, "bite_interval": 0.5, "reward": 100 } } })");
    check(loadingFails(path), "missing health");
}

void testWrongType() {
    const std::string path = writeTempFile("pvz_wrong_type.json", R"({ "zombies": {
        "Basic": { "health": "a lot", "speed": 0.2, "bite_damage": 50, "bite_interval": 0.5, "reward": 100 } } })");
    check(loadingFails(path), "health is text");
}

void testInvalidJson() {
    const std::string path = writeTempFile("pvz_invalid.json", R"({ "zombies": { "Basic": { "health": 270, }, } })");
    check(loadingFails(path), "invalid JSON");
}

void testMissingZombiesSection() {
    const std::string path = writeTempFile("pvz_no_zombies.json", R"({ "plants": {} })");
    check(loadingFails(path), "no zombies section");
}

// A valid plants section, so the zombie tests below only fail because of the zombies.
const std::string validPlants = R"("plants": {
    "WallNut": { "cost": 50, "cooldown": 30.0, "health": 4000 } })";

// The zombie-specific keys are required for that zombie.
void testNewspaperWithoutAngrySpeed() {
    const std::string path = writeTempFile("pvz_no_angry_speed.json", "{ " + validPlants + R"(, "zombies": {
        "Newspaper": { "health": 270, "armour": 150, "speed": 0.2, "bite_damage": 50,
                       "bite_interval": 0.5, "angry_bite_interval": 0.25, "reward": 250 } } })");
    check(loadingFails(path), "Newspaper without angry_speed");
}

void testNewspaperWithoutAngryBiteInterval() {
    const std::string path = writeTempFile("pvz_no_angry_bite.json", "{ " + validPlants + R"(, "zombies": {
        "Newspaper": { "health": 270, "armour": 150, "speed": 0.2, "angry_speed": 0.45, "bite_damage": 50,
                       "bite_interval": 0.5, "reward": 250 } } })");
    check(loadingFails(path), "Newspaper without angry_bite_interval");
}

void testPoleVaultingWithoutWalkSpeed() {
    const std::string path = writeTempFile("pvz_no_walk_speed.json", "{ " + validPlants + R"(, "zombies": {
        "PoleVaulting": { "health": 500, "speed": 0.4, "bite_damage": 50, "bite_interval": 0.5, "reward": 250 } } })");
    check(loadingFails(path), "PoleVaulting without walk_speed");
}

// A Basic zombie doesn't need those keys: the file loads.
void testBasicWithoutSpecialKeys() {
    const std::string path = writeTempFile("pvz_basic_only.json", "{ " + validPlants + ", " + validZombies + ", " + validSingleSections + " }");
    check(!loadingFails(path), "Basic without walk_speed or angry keys loads");
}

void testUnknownPlant() {
    const std::string path = writeTempFile("pvz_unknown_plant.json", "{ " + validZombies + R"(, "plants": {
        "Repeater": { "cost": 200, "cooldown": 7.5, "health": 300 } } })");
    check(loadingFails(path), "unknown plant name");
}

// A Sunflower without first_sun: the plant-specific keys are required too.
void testMissingPlantSpecificKey() {
    const std::string path = writeTempFile("pvz_missing_first_sun.json", "{ " + validZombies + R"(, "plants": {
        "Sunflower": { "cost": 50, "cooldown": 7.5, "health": 300, "sun_interval": 24.0 } } })");
    check(loadingFails(path), "Sunflower without first_sun");
}

void testMissingPlantCost() {
    const std::string path = writeTempFile("pvz_missing_cost.json", "{ " + validZombies + R"(, "plants": {
        "WallNut": { "cooldown": 30.0, "health": 4000 } } })");
    check(loadingFails(path), "WallNut without cost");
}

void testMissingPlantsSection() {
    const std::string path = writeTempFile("pvz_no_plants.json", "{ " + validZombies + " }");
    check(loadingFails(path), "no plants section");
}

// Sanity check for the helper: a file with valid zombies and a valid plant loads.
void testValidSmallFile() {
    const std::string path = writeTempFile("pvz_valid_small.json", "{ " + validZombies + ", " + validSingleSections + R"(, "plants": {
        "WallNut": { "cost": 50, "cooldown": 30.0, "health": 4000 } } })");
    check(!loadingFails(path), "small valid file loads");
}

// PROJECTILE, SUN AND LAWN MOWER ===================================================================

// The single sections of the real config/stats.json, converted like the zombies and plants.
void testRealSingleSections() {
    Stats stats;
    try {
        stats = ConfigLoader::loadStats("config/stats.json");
    } catch (const std::exception& error) {
        check(false, std::string("loading config/stats.json: ") + error.what());
        return;
    }
    check(almostEqual(stats.projectile.speed, logic::cellsPerSecondToWorldPerTick(5.0f), 0.0000001f),
          "projectile speed: 5 cells/s converted");
    check(stats.sun.value == 25, "sun value");
    check(stats.sun.lifetime == 600, "sun lifetime: 10 s = 600 ticks");
    check(almostEqual(stats.sun.fallSpeed, logic::cellsPerSecondToWorldPerTick(0.5f), 0.0000001f),
          "sun fall speed: 0.5 cells/s converted");
    check(almostEqual(stats.lawnMower.speed, logic::cellsPerSecondToWorldPerTick(4.0f), 0.0000001f),
          "lawn mower speed: 4 cells/s converted");
}

// A lifetime that isn't a whole number of seconds is still converted correctly.
void testSunLifetimeNotWholeSeconds() {
    const std::string path = writeTempFile("pvz_sun_lifetime.json", "{ " + validPlants + ", " + validZombies + R"(,
        "projectile": { "speed": 5.0 },
        "sun": { "value": 25, "lifetime": 2.5, "fall_speed": 0.5 },
        "lawn_mower": { "speed": 4.0 } })");
    try {
        const Stats stats = ConfigLoader::loadStats(path);
        check(stats.sun.lifetime == 150, "sun lifetime 2.5 s = 150 ticks");
    } catch (const std::exception& error) {
        check(false, std::string("loading a sun lifetime of 2.5: ") + error.what());
    }
}

// Every single section and every field in it is required.
void testMissingSingleSections() {
    const std::string start = "{ " + validPlants + ", " + validZombies + ", ";
    const std::string projectile = R"("projectile": { "speed": 5.0 })";
    const std::string sun = R"("sun": { "value": 25, "lifetime": 10.0, "fall_speed": 0.5 })";
    const std::string mower = R"("lawn_mower": { "speed": 4.0 })";

    check(loadingFails(writeTempFile("pvz_no_projectile.json", start + sun + ", " + mower + " }")),
          "no projectile section");
    check(loadingFails(writeTempFile("pvz_no_sun.json", start + projectile + ", " + mower + " }")),
          "no sun section");
    check(loadingFails(writeTempFile("pvz_no_mower.json", start + projectile + ", " + sun + " }")),
          "no lawn_mower section");

    check(loadingFails(writeTempFile("pvz_no_projectile_speed.json",
              start + R"("projectile": { }, )" + sun + ", " + mower + " }")),
          "projectile without speed");
    check(loadingFails(writeTempFile("pvz_no_sun_value.json",
              start + projectile + R"(, "sun": { "lifetime": 10.0, "fall_speed": 0.5 }, )" + mower + " }")),
          "sun without value");
    check(loadingFails(writeTempFile("pvz_no_sun_lifetime.json",
              start + projectile + R"(, "sun": { "value": 25, "fall_speed": 0.5 }, )" + mower + " }")),
          "sun without lifetime");
    check(loadingFails(writeTempFile("pvz_no_sun_fall_speed.json",
              start + projectile + R"(, "sun": { "value": 25, "lifetime": 10.0 }, )" + mower + " }")),
          "sun without fall_speed");
    check(loadingFails(writeTempFile("pvz_no_mower_speed.json",
              start + projectile + ", " + sun + R"(, "lawn_mower": { } })")),
          "lawn_mower without speed");
}

} // namespace


int main() {
    testRealStatsFile();
    testRealPlants();
    testMissingFile();
    testUnknownZombie();
    testMissingKey();
    testWrongType();
    testInvalidJson();
    testMissingZombiesSection();
    testNewspaperWithoutAngrySpeed();
    testNewspaperWithoutAngryBiteInterval();
    testPoleVaultingWithoutWalkSpeed();
    testBasicWithoutSpecialKeys();
    testUnknownPlant();
    testMissingPlantSpecificKey();
    testMissingPlantCost();
    testMissingPlantsSection();
    testValidSmallFile();
    testRealSingleSections();
    testSunLifetimeNotWholeSeconds();
    testMissingSingleSections();
    return tests::result();
}
