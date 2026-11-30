#include "logic/config/ConfigLoader.h"
#include "logic/core/Types.h"
#include "logic/errors/ConfigError.h"
#include "tests/TestHelpers.h"

#include <exception>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>

using logic::ConfigError;
using logic::ConfigLoader;
using logic::PlantType;
using logic::Stats;
using logic::ZombieType;
using tests::almostEqual;
using tests::check;

namespace {

// REAL FILE ========================================================================================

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
    // Sun falls vertically, so it is converted with the cell HEIGHT (2/5), not the width.
    check(almostEqual(stats.sun.fallSpeed, 0.5f * (2.0f / 5.0f) / 60.0f, 0.0000001f),
          "sun fall speed: 0.5 cells/s converted vertically");
    check(almostEqual(stats.lawnMower.speed, logic::cellsPerSecondToWorldPerTick(4.0f), 0.0000001f),
          "lawn mower speed: 4 cells/s converted");
    check(stats.score.sunCollected == 5 && stats.score.lawnMowerTriggered == -500 && stats.score.levelCleared == 1000
              && stats.score.unusedLawnMower == 250,
          "the score section (the mower penalty stays negative)");
}

// HELPERS FOR WRONG FILES ==========================================================================

// Writes a temporary JSON file for one test and returns its path.
std::string writeTempFile(const std::string& name, const std::string& content) {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / name;
    std::ofstream file{path};
    file << content;
    return path.string();
}

// A complete, valid stats file as separate pieces, so a test can change, add or remove exactly one
// thing and be sure the file only fails because of that.
struct StatsFile {
    std::map<std::string, std::string> zombies{
        {"Basic", R"({ "health": 270, "speed": 0.2, "bite_damage": 50, "bite_interval": 0.5, "reward": 100 })"},
        {"Conehead", R"({ "health": 270, "armour": 370, "speed": 0.2, "bite_damage": 50, "bite_interval": 0.5, "reward": 200 })"},
        {"Buckethead", R"({ "health": 270, "armour": 1100, "speed": 0.2, "bite_damage": 50, "bite_interval": 0.5, "reward": 300 })"},
        {"PoleVaulting", R"({ "health": 500, "speed": 0.4, "walk_speed": 0.2, "bite_damage": 50, "bite_interval": 0.5, "reward": 250 })"},
        {"Newspaper", R"({ "health": 270, "armour": 150, "speed": 0.2, "angry_speed": 0.45, "bite_damage": 50, "bite_interval": 0.5, "angry_bite_interval": 0.25, "reward": 250 })"}};
    std::map<std::string, std::string> plants{
        {"Sunflower", R"({ "cost": 50, "cooldown": 7.5, "health": 300, "first_sun": 7.0, "sun_interval": 24.0 })"},
        {"Peashooter", R"({ "cost": 100, "cooldown": 7.5, "health": 300, "damage": 20, "fire_interval": 1.5 })"},
        {"SnowPea", R"({ "cost": 175, "cooldown": 7.5, "health": 300, "damage": 20, "fire_interval": 1.5, "slow_factor": 0.5, "slow_duration": 10.0 })"},
        {"WallNut", R"({ "cost": 50, "cooldown": 30.0, "health": 4000 })"},
        {"PotatoMine", R"({ "cost": 25, "cooldown": 30.0, "health": 300, "arm_time": 15.0 })"},
        {"CherryBomb", R"({ "cost": 150, "cooldown": 50.0, "health": 300, "fuse_time": 1.2 })"},
        {"Torchwood", R"({ "cost": 175, "cooldown": 7.5, "health": 300, "damage_multiplier": 2.0 })"}};
    // Every other top-level section, as its JSON value. "zombies" and "plants" are built from the maps
    // above, unless a test puts its own value for them in here.
    std::map<std::string, std::string> sections{
        {"projectile", R"({ "speed": 5.0 })"},
        {"sun", R"({ "value": 25, "lifetime": 10.0, "fall_speed": 0.5 })"},
        {"lawn_mower", R"({ "speed": 4.0 })"},
        {"score", R"({ "sun_collected": 5, "lawn_mower_triggered": -500, "level_cleared": 1000, "unused_lawn_mower": 250 })"}};
    bool withZombies = true;
    bool withPlants = true;

    [[nodiscard]] static std::string toObject(const std::map<std::string, std::string>& entries) {
        std::string json = "{ ";
        bool first = true;
        for (const auto& [name, value] : entries) {
            json += (first ? "" : ", ") + ("\"" + name + "\": " + value);
            first = false;
        }
        return json + " }";
    }

    [[nodiscard]] std::string toJson() const {
        std::map<std::string, std::string> all = sections;
        if (withZombies && !all.contains("zombies")) {
            all["zombies"] = toObject(zombies);
        }
        if (withPlants && !all.contains("plants")) {
            all["plants"] = toObject(plants);
        }
        return toObject(all);
    }

    // Writes the file and returns its path.
    [[nodiscard]] std::string write(const std::string& name) const {
        return writeTempFile(name, toJson());
    }
};

// What happened when loading a file.
struct LoadResult {
    bool loaded = false;      // no exception at all
    bool configError = false; // a ConfigError (and not some other exception)
    std::string file;
    std::string key;
    std::string message;
};

LoadResult load(const std::string& path) {
    LoadResult result;
    try {
        ConfigLoader::loadStats(path);
        result.loaded = true;
    } catch (const ConfigError& error) {
        result.configError = true;
        result.file = error.getFile();
        result.key = error.getKey();
        result.message = error.what();
    } catch (const std::exception& error) {
        result.message = error.what();
    }
    return result;
}

// Checks that loading the file gives a ConfigError for exactly this key, and that the message says
// which file and which key.
void checkConfigError(const std::string& path, const std::string& expectedKey, const std::string& name) {
    const LoadResult result = load(path);
    check(result.configError, name + ": a ConfigError (got: " + (result.loaded ? "no error" : result.message) + ")");
    check(result.file == path, name + ": the file is " + path);
    check(result.key == expectedKey, name + ": the key is '" + expectedKey + "' (got '" + result.key + "')");
    check(result.message.find(path) != std::string::npos, name + ": the message names the file");
    check(result.message.find(expectedKey) != std::string::npos, name + ": the message names the key");
}

void checkLoads(const std::string& path, const std::string& name) {
    const LoadResult result = load(path);
    check(result.loaded, name + " (got: " + result.message + ")");
}

// THE WHOLE FILE ===================================================================================

void testCompleteFileLoads() {
    checkLoads(StatsFile{}.write("pvz_complete.json"), "a complete file loads");
}

void testMissingFile() {
    checkConfigError("this/file/does/not/exist.json", "", "missing file");
}

void testInvalidJson() {
    const std::string path = writeTempFile("pvz_invalid.json", R"({ "zombies": { "Basic": { "health": 270, }, } })");
    checkConfigError(path, "", "invalid JSON");
}

// ZOMBIES ==========================================================================================

void testMissingZombiesSection() {
    StatsFile file;
    file.withZombies = false;
    checkConfigError(file.write("pvz_no_zombies.json"), "zombies", "no zombies section");
}

void testZombiesNotAnObject() {
    StatsFile file;
    file.sections["zombies"] = "[ 1, 2, 3 ]";
    checkConfigError(file.write("pvz_zombies_list.json"), "zombies", "zombies is a list");
}

void testUnknownZombie() {
    StatsFile file;
    file.zombies["Basik"] = file.zombies["Basic"];
    checkConfigError(file.write("pvz_unknown_zombie.json"), "zombies.Basik", "unknown zombie name");
}

void testMissingZombie() {
    StatsFile file;
    file.zombies.erase("Newspaper");
    checkConfigError(file.write("pvz_missing_newspaper.json"), "zombies.Newspaper", "Newspaper missing from the file");
}

void testMissingKey() {
    StatsFile file;
    file.zombies["Basic"] = R"({ "speed": 0.2, "bite_damage": 50, "bite_interval": 0.5, "reward": 100 })";
    checkConfigError(file.write("pvz_missing_key.json"), "zombies.Basic.health", "missing health");
}

void testWrongType() {
    StatsFile file;
    file.zombies["Basic"] = R"({ "health": "a lot", "speed": 0.2, "bite_damage": 50, "bite_interval": 0.5, "reward": 100 })";
    checkConfigError(file.write("pvz_wrong_type.json"), "zombies.Basic.health", "health is text");
}

// A whole number is required where the game counts (health, cost, ...).
void testFractionWhereWholeNumber() {
    StatsFile file;
    file.zombies["Basic"] = R"({ "health": 270.5, "speed": 0.2, "bite_damage": 50, "bite_interval": 0.5, "reward": 100 })";
    checkConfigError(file.write("pvz_fraction_health.json"), "zombies.Basic.health", "health 270.5");
}

// A whole number is fine where any number is allowed (speeds, times).
void testWholeNumberWhereNumber() {
    StatsFile file;
    file.zombies["Basic"] = R"({ "health": 270, "speed": 1, "bite_damage": 50, "bite_interval": 1, "reward": 100 })";
    checkLoads(file.write("pvz_whole_speed.json"), "speed 1 and bite_interval 1 (no decimal point) load");
}

// Armour is optional, but if it is there it must be a whole number.
void testWrongArmourType() {
    StatsFile file;
    file.zombies["Conehead"] = R"({ "health": 270, "armour": "cone", "speed": 0.2, "bite_damage": 50, "bite_interval": 0.5, "reward": 200 })";
    checkConfigError(file.write("pvz_armour_text.json"), "zombies.Conehead.armour", "armour is text");
}

// The zombie-specific keys are required for that zombie.
void testNewspaperWithoutAngrySpeed() {
    StatsFile file;
    file.zombies["Newspaper"] = R"({ "health": 270, "armour": 150, "speed": 0.2, "bite_damage": 50, "bite_interval": 0.5, "angry_bite_interval": 0.25, "reward": 250 })";
    checkConfigError(file.write("pvz_no_angry_speed.json"), "zombies.Newspaper.angry_speed", "Newspaper without angry_speed");
}

void testNewspaperWithoutAngryBiteInterval() {
    StatsFile file;
    file.zombies["Newspaper"] = R"({ "health": 270, "armour": 150, "speed": 0.2, "angry_speed": 0.45, "bite_damage": 50, "bite_interval": 0.5, "reward": 250 })";
    checkConfigError(file.write("pvz_no_angry_bite.json"), "zombies.Newspaper.angry_bite_interval", "Newspaper without angry_bite_interval");
}

void testPoleVaultingWithoutWalkSpeed() {
    StatsFile file;
    file.zombies["PoleVaulting"] = R"({ "health": 500, "speed": 0.4, "bite_damage": 50, "bite_interval": 0.5, "reward": 250 })";
    checkConfigError(file.write("pvz_no_walk_speed.json"), "zombies.PoleVaulting.walk_speed", "PoleVaulting without walk_speed");
}

// PLANTS ===========================================================================================

void testMissingPlantsSection() {
    StatsFile file;
    file.withPlants = false;
    checkConfigError(file.write("pvz_no_plants.json"), "plants", "no plants section");
}

void testUnknownPlant() {
    StatsFile file;
    file.plants["Repeater"] = R"({ "cost": 200, "cooldown": 7.5, "health": 300 })";
    checkConfigError(file.write("pvz_unknown_plant.json"), "plants.Repeater", "unknown plant name");
}

void testMissingPlant() {
    StatsFile file;
    file.plants.erase("Torchwood");
    checkConfigError(file.write("pvz_missing_torchwood.json"), "plants.Torchwood", "Torchwood missing from the file");
}

// A Sunflower without first_sun: the plant-specific keys are required too.
void testMissingPlantSpecificKey() {
    StatsFile file;
    file.plants["Sunflower"] = R"({ "cost": 50, "cooldown": 7.5, "health": 300, "sun_interval": 24.0 })";
    checkConfigError(file.write("pvz_missing_first_sun.json"), "plants.Sunflower.first_sun", "Sunflower without first_sun");
}

void testMissingPlantCost() {
    StatsFile file;
    file.plants["WallNut"] = R"({ "cooldown": 30.0, "health": 4000 })";
    checkConfigError(file.write("pvz_missing_cost.json"), "plants.WallNut.cost", "WallNut without cost");
}

void testNegativeCost() {
    StatsFile file;
    file.plants["WallNut"] = R"({ "cost": -50, "cooldown": 30.0, "health": 4000 })";
    const std::string path = file.write("pvz_negative_cost.json");
    checkConfigError(path, "plants.WallNut.cost", "negative cost");
    check(load(path).message.find("negative") != std::string::npos, "negative cost: the message says why");
}

// A free plant is fine: only a negative cost is an error.
void testZeroCost() {
    StatsFile file;
    file.plants["WallNut"] = R"({ "cost": 0, "cooldown": 30.0, "health": 4000 })";
    checkLoads(file.write("pvz_zero_cost.json"), "cost 0 loads");
}

// PROJECTILE, SUN AND LAWN MOWER ===================================================================


// A lifetime that isn't a whole number of seconds is still converted correctly.
void testSunLifetimeNotWholeSeconds() {
    StatsFile file;
    file.sections["sun"] = R"({ "value": 25, "lifetime": 2.5, "fall_speed": 0.5 })";
    const std::string path = file.write("pvz_sun_lifetime.json");
    try {
        const Stats stats = ConfigLoader::loadStats(path);
        check(stats.sun.lifetime == 150, "sun lifetime 2.5 s = 150 ticks");
    } catch (const std::exception& error) {
        check(false, std::string("loading a sun lifetime of 2.5: ") + error.what());
    }
}

// Every single section and every field in it is required, with the right type.
void testSingleSectionErrors() {
    struct Case {
        std::string section;
        std::string value; // empty = remove the whole section
        std::string expectedKey;
        std::string name;
    };
    const Case cases[] = {
        {"projectile", "", "projectile", "no projectile section"},
        {"sun", "", "sun", "no sun section"},
        {"lawn_mower", "", "lawn_mower", "no lawn_mower section"},
        {"projectile", "5.0", "projectile", "projectile is a number, not an object"},
        {"projectile", "{ }", "projectile.speed", "projectile without speed"},
        {"sun", R"({ "lifetime": 10.0, "fall_speed": 0.5 })", "sun.value", "sun without value"},
        {"sun", R"({ "value": 25, "fall_speed": 0.5 })", "sun.lifetime", "sun without lifetime"},
        {"sun", R"({ "value": 25, "lifetime": 10.0 })", "sun.fall_speed", "sun without fall_speed"},
        {"sun", R"({ "value": 25.5, "lifetime": 10.0, "fall_speed": 0.5 })", "sun.value", "sun value 25.5"},
        {"lawn_mower", "{ }", "lawn_mower.speed", "lawn_mower without speed"},
        {"lawn_mower", R"({ "speed": "fast" })", "lawn_mower.speed", "lawn_mower speed is text"},
        {"score", "", "score", "no score section"},
        {"score", R"({ "lawn_mower_triggered": -500, "level_cleared": 1000, "unused_lawn_mower": 250 })",
         "score.sun_collected", "score without sun_collected"},
        {"score", R"({ "sun_collected": 5, "level_cleared": 1000, "unused_lawn_mower": 250 })",
         "score.lawn_mower_triggered", "score without lawn_mower_triggered"},
        {"score", R"({ "sun_collected": 5, "lawn_mower_triggered": -500, "unused_lawn_mower": 250 })",
         "score.level_cleared", "score without level_cleared"},
        {"score", R"({ "sun_collected": 5, "lawn_mower_triggered": -500, "level_cleared": 1000 })",
         "score.unused_lawn_mower", "score without unused_lawn_mower"},
        {"score", R"({ "sun_collected": 5.5, "lawn_mower_triggered": -500, "level_cleared": 1000, "unused_lawn_mower": 250 })",
         "score.sun_collected", "score sun_collected 5.5"},
    };
    int number = 0;
    for (const Case& testCase : cases) {
        StatsFile file;
        if (testCase.value.empty()) {
            file.sections.erase(testCase.section);
        } else {
            file.sections[testCase.section] = testCase.value;
        }
        const std::string path = file.write("pvz_single_" + std::to_string(number++) + ".json");
        checkConfigError(path, testCase.expectedKey, testCase.name);
    }
}

} // namespace

int main() {
    testRealStatsFile();
    testRealPlants();
    testRealSingleSections();

    testCompleteFileLoads();
    testMissingFile();
    testInvalidJson();

    testMissingZombiesSection();
    testZombiesNotAnObject();
    testUnknownZombie();
    testMissingZombie();
    testMissingKey();
    testWrongType();
    testFractionWhereWholeNumber();
    testWholeNumberWhereNumber();
    testWrongArmourType();
    testNewspaperWithoutAngrySpeed();
    testNewspaperWithoutAngryBiteInterval();
    testPoleVaultingWithoutWalkSpeed();

    testMissingPlantsSection();
    testUnknownPlant();
    testMissingPlant();
    testMissingPlantSpecificKey();
    testMissingPlantCost();
    testNegativeCost();
    testZeroCost();

    testSunLifetimeNotWholeSeconds();
    testSingleSectionErrors();
    return tests::result();
}
