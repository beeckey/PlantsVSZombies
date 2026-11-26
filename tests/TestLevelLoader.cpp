#include "logic/config/ConfigLoader.h"
#include "logic/config/LevelConfig.h"
#include "logic/core/Types.h"
#include "logic/errors/ConfigError.h"
#include "tests/TestHelpers.h"

#include <exception>
#include <filesystem>
#include <fstream>
#include <string>

using logic::ConfigError;
using logic::ConfigLoader;
using logic::LevelConfig;
using logic::PlantType;
using logic::ZombieType;
using tests::check;

namespace {

// HELPERS ==========================================================================================

// Writes a temporary level file for one test and returns its path.
std::string writeTempFile(const std::string& name, const std::string& content) {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / name;
    std::ofstream file{path};
    file << content;
    return path.string();
}

// A complete, valid level as separate pieces, so a test can change exactly one thing.
struct LevelFile {
    std::string startingSun = "150";
    std::string skySunInterval = "10.0";
    std::string plants = R"([ "Sunflower", "Peashooter", "WallNut" ])";
    std::string waves = R"([
        { "time": 20.0, "zombies": [ { "type": "Basic", "lane": 2 } ] },
        { "time": 45.0, "zombies": [ { "type": "Basic", "lane": "random" }, { "type": "Conehead", "lane": 0 } ] },
        { "time": 90.0, "zombies": [ { "type": "Buckethead", "lane": 4 } ] }
    ])";

    [[nodiscard]] std::string write(const std::string& name) const {
        std::string json = "{ ";
        bool first = true;
        auto add = [&](const std::string& key, const std::string& value) {
            if (value.empty()) {
                return; // empty = leave the key out (for "missing" tests)
            }
            json += (first ? "" : ", ") + ("\"" + key + "\": " + value);
            first = false;
        };
        add("starting_sun", startingSun);
        add("sky_sun_interval", skySunInterval);
        add("plants", plants);
        add("waves", waves);
        return writeTempFile(name, json + " }");
    }
};

struct LoadResult {
    bool loaded = false;      // no exception at all
    bool configError = false; // a ConfigError (and not some other exception)
    std::string file;
    std::string key;
    std::string message;
    LevelConfig level;
};

LoadResult load(const std::string& path) {
    LoadResult result;
    try {
        result.level = ConfigLoader::loadLevel(path);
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

// Loading must give a ConfigError for exactly this key (and the message names file and key).
void checkConfigError(const std::string& path, const std::string& expectedKey, const std::string& name) {
    const LoadResult result = load(path);
    check(result.configError, name + ": a ConfigError (got: " + (result.loaded ? "no error" : result.message) + ")");
    check(result.file == path, name + ": the file is " + path);
    check(result.key == expectedKey, name + ": the key is '" + expectedKey + "' (got '" + result.key + "')");
    check(result.message.find(expectedKey) != std::string::npos, name + ": the message names the key");
}

// A VALID LEVEL ====================================================================================

void testValidLevel() {
    const LoadResult result = load(LevelFile{}.write("pvz_level_valid.json"));
    check(result.loaded, "a valid level loads (got: " + result.message + ")");
    if (!result.loaded) {
        return;
    }
    const LevelConfig& level = result.level;

    check(level.startingSun == 150, "starting sun");
    check(level.skySunInterval == 600, "sky sun interval: 10 s = 600 ticks");

    check(level.availablePlants.size() == 3, "3 plants");
    check(level.availablePlants[0] == PlantType::Sunflower && level.availablePlants[1] == PlantType::Peashooter
              && level.availablePlants[2] == PlantType::WallNut,
          "plants in the order of the file (= the order of the seed packets)");

    check(level.waves.size() == 3, "3 waves");
    check(level.waves[0].time == 1200 && level.waves[1].time == 2700 && level.waves[2].time == 5400,
          "wave times converted to ticks");

    check(level.waves[0].zombies.size() == 1, "wave 0: 1 zombie");
    check(level.waves[0].zombies[0].type == ZombieType::Basic, "wave 0: a Basic");
    check(level.waves[0].zombies[0].lane == 2, "wave 0: in lane 2");

    check(level.waves[1].zombies.size() == 2, "wave 1: 2 zombies");
    check(!level.waves[1].zombies[0].lane.has_value(), "\"random\" -> no lane (the World picks one)");
    check(level.waves[1].zombies[1].type == ZombieType::Conehead, "wave 1: then a Conehead");
    check(level.waves[1].zombies[1].lane == 0, "lane 0 is a real lane, not 'random'");

    check(level.waves[2].zombies[0].type == ZombieType::Buckethead && level.waves[2].zombies[0].lane == 4,
          "wave 2: a Buckethead in lane 4 (the last lane)");
}

// Zero sky sun: allowed, means no sun from the sky. Waves at the same time: allowed.
void testAllowedEdgeCases() {
    LevelFile file;
    file.skySunInterval = "0";
    file.waves = R"([ { "time": 20.0, "zombies": [] }, { "time": 20.0, "zombies": [ { "type": "Newspaper", "lane": 1 } ] } ])";
    const LoadResult result = load(file.write("pvz_level_edges.json"));
    check(result.loaded, "sky sun 0, two waves at the same time and an empty wave load (got: " + result.message + ")");
    if (result.loaded) {
        check(result.level.skySunInterval == 0, "sky sun interval 0 = no sky sun");
        check(result.level.waves[1].zombies[0].type == ZombieType::Newspaper, "the zombie of the second wave");
    }
}

// The level files of the game itself must load (once they are filled in).
void testRealLevels() {
    for (const std::string name : {"levels/level1.json", "levels/level2.json", "levels/level3.json"}) {
        if (std::filesystem::file_size(name) == 0) {
            continue; // not written yet
        }
        const LoadResult result = load(name);
        check(result.loaded, name + " loads (got: " + result.message + ")");
    }
}

// THE FILE =========================================================================================

void testMissingFile() {
    checkConfigError("this/level/does/not/exist.json", "", "missing file");
}

void testInvalidJson() {
    checkConfigError(writeTempFile("pvz_level_invalid.json", R"({ "starting_sun": 150, })"), "", "invalid JSON");
}

// SUN ==============================================================================================

void testSunErrors() {
    LevelFile missing;
    missing.startingSun = "";
    checkConfigError(missing.write("pvz_level_no_sun.json"), "starting_sun", "starting_sun missing");

    LevelFile notWhole;
    notWhole.startingSun = "150.5";
    checkConfigError(notWhole.write("pvz_level_sun_float.json"), "starting_sun", "starting_sun not a whole number");

    LevelFile negative;
    negative.startingSun = "-50";
    checkConfigError(negative.write("pvz_level_sun_negative.json"), "starting_sun", "starting_sun negative");

    LevelFile noInterval;
    noInterval.skySunInterval = "";
    checkConfigError(noInterval.write("pvz_level_no_interval.json"), "sky_sun_interval", "sky_sun_interval missing");

    LevelFile textInterval;
    textInterval.skySunInterval = R"("often")";
    checkConfigError(textInterval.write("pvz_level_interval_text.json"), "sky_sun_interval", "sky_sun_interval is text");

    LevelFile negativeInterval;
    negativeInterval.skySunInterval = "-10.0";
    checkConfigError(negativeInterval.write("pvz_level_interval_negative.json"), "sky_sun_interval",
                     "sky_sun_interval negative");
}

// PLANTS ===========================================================================================

void testPlantErrors() {
    LevelFile missing;
    missing.plants = "";
    checkConfigError(missing.write("pvz_level_no_plants.json"), "plants", "plants missing");

    LevelFile notArray;
    notArray.plants = R"("Sunflower")";
    checkConfigError(notArray.write("pvz_level_plants_string.json"), "plants", "plants not an array");

    LevelFile unknown;
    unknown.plants = R"([ "Sunflower", "Peashoter" ])";
    checkConfigError(unknown.write("pvz_level_plant_unknown.json"), "plants[1]", "unknown plant: says which one");

    LevelFile notString;
    notString.plants = R"([ "Sunflower", "WallNut", 3 ])";
    checkConfigError(notString.write("pvz_level_plant_number.json"), "plants[2]", "a plant that is a number");
}

// WAVES ============================================================================================

void testWaveErrors() {
    LevelFile missing;
    missing.waves = "";
    checkConfigError(missing.write("pvz_level_no_waves.json"), "waves", "waves missing");

    LevelFile notArray;
    notArray.waves = R"({ "time": 20.0 })";
    checkConfigError(notArray.write("pvz_level_waves_object.json"), "waves", "waves not an array");

    LevelFile noTime;
    noTime.waves = R"([ { "zombies": [] } ])";
    checkConfigError(noTime.write("pvz_level_wave_no_time.json"), "waves[0].time", "wave without time");

    LevelFile decreasing;
    decreasing.waves = R"([ { "time": 20.0, "zombies": [] }, { "time": 45.0, "zombies": [] }, { "time": 30.0, "zombies": [] } ])";
    checkConfigError(decreasing.write("pvz_level_wave_decreasing.json"), "waves[2].time", "wave times decrease");

    LevelFile noZombies;
    noZombies.waves = R"([ { "time": 20.0 } ])";
    checkConfigError(noZombies.write("pvz_level_wave_no_zombies.json"), "waves[0].zombies", "wave without zombies");
}

// ZOMBIES IN A WAVE ================================================================================

void testZombieErrors() {
    LevelFile noType;
    noType.waves = R"([ { "time": 20.0, "zombies": [ { "type": "Basic", "lane": 0 }, { "lane": 1 } ] } ])";
    checkConfigError(noType.write("pvz_level_zombie_no_type.json"), "waves[0].zombies[1].type", "zombie without type");

    LevelFile unknown;
    unknown.waves = R"([ { "time": 20.0, "zombies": [] }, { "time": 30.0, "zombies": [ { "type": "Basik", "lane": 0 } ] } ])";
    checkConfigError(unknown.write("pvz_level_zombie_unknown.json"), "waves[1].zombies[0].type", "unknown zombie");

    LevelFile noLane;
    noLane.waves = R"([ { "time": 20.0, "zombies": [ { "type": "Basic" } ] } ])";
    checkConfigError(noLane.write("pvz_level_zombie_no_lane.json"), "waves[0].zombies[0].lane", "zombie without lane");

    LevelFile laneTooBig;
    laneTooBig.waves = R"([ { "time": 20.0, "zombies": [ { "type": "Basic", "lane": 5 } ] } ])";
    checkConfigError(laneTooBig.write("pvz_level_lane_5.json"), "waves[0].zombies[0].lane", "lane 5 (only 0-4)");

    LevelFile laneNegative;
    laneNegative.waves = R"([ { "time": 20.0, "zombies": [ { "type": "Basic", "lane": -1 } ] } ])";
    checkConfigError(laneNegative.write("pvz_level_lane_negative.json"), "waves[0].zombies[0].lane", "lane -1");

    LevelFile laneText;
    laneText.waves = R"([ { "time": 20.0, "zombies": [ { "type": "Basic", "lane": "left" } ] } ])";
    checkConfigError(laneText.write("pvz_level_lane_text.json"), "waves[0].zombies[0].lane", "lane text other than random");

    LevelFile laneFloat;
    laneFloat.waves = R"([ { "time": 20.0, "zombies": [ { "type": "Basic", "lane": 2.5 } ] } ])";
    checkConfigError(laneFloat.write("pvz_level_lane_float.json"), "waves[0].zombies[0].lane", "lane 2.5");
}

} // namespace

int main() {
    testValidLevel();
    testAllowedEdgeCases();
    testRealLevels();
    testMissingFile();
    testInvalidJson();
    testSunErrors();
    testPlantErrors();
    testWaveErrors();
    testZombieErrors();
    return tests::result();
}
