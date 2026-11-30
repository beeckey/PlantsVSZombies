#include "gui/TextureAtlas.h"
#include <fstream>
#include <nlohmann/json.hpp>
#include "logic/errors/ConfigError.h"
#include <filesystem>

namespace gui {

void TextureAtlas::load(const std::string& jsonPath) {
    path = jsonPath;

    //open & parse
    std::ifstream file{path};
    if (!file.is_open()) { throw logic::ConfigError{path, "", "cannot open the file"}; }
    nlohmann::json data;
    try {
        data = nlohmann::json::parse(file);
    } catch (const nlohmann::json::exception& error) {
        throw logic::ConfigError{path, "", error.what()};
    }

    //read everything
    try {
        //pages
        const std::filesystem::path folder = std::filesystem::path{path}.parent_path();
        for (const nlohmann::json& name : data.at("pages")) {
            sf::Texture texture;
            if (!texture.loadFromFile(folder / name.get<std::string>())) {
                throw logic::ConfigError{path, "pages", "cannot load " + name.get<std::string>()};
            }
            pages.push_back(std::move(texture));
        }

        //animations
        for (const auto& [name, values] : data.at("animations").items()) {
            AnimationClip clip;
            for (const nlohmann::json& frame : values.at("frames")) {
                const int page = frame.at(0).get<int>();
                const int x = frame.at(1).get<int>();
                const int y = frame.at(2).get<int>();
                const int width = frame.at(3).get<int>();
                const int height = frame.at(4).get<int>();
                clip.frames.push_back(Frame{page, sf::IntRect{{x, y}, {width, height}}});
            }
            clip.fps = values.at("fps").get<float>();
            clip.loop = values.at("loop").get<bool>();
            clip.origin = sf::Vector2f{values.at("origin").at(0).get<float>(), values.at("origin").at(1).get<float>()};
            if (values.contains("ground_distance")) {
                clip.groundDistance = values.at("ground_distance").get<float>();
            }
            clips[name] = clip;
        }
    } catch (const nlohmann::json::exception& error) {      // einde van de try, en meteen de catch
        throw logic::ConfigError{path, "", error.what()};
    }
}

const AnimationClip& TextureAtlas::getClip(std::string_view name) const {
    auto found = clips.find(name);
    if (found == clips.end()) {
        throw logic::ConfigError{path, std::string{name}, "unknown animation"};
    }
    return found->second;
}

const sf::Texture& TextureAtlas::getPage(int page) const {
    return pages.at(page);
}

} // namespace gui
