#include "logic/config/ConfigLoader.h"
#include "logic/core/Types.h"
#include "tests/TestHelpers.h"

#include <exception>
#include <filesystem>
#include <fstream>
#include <string>

using logic::ConfigLoader;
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

} // namespace

int main() {
    testRealStatsFile();
    testMissingFile();
    testUnknownZombie();
    testMissingKey();
    testWrongType();
    testInvalidJson();
    testMissingZombiesSection();
    return tests::result();
}
