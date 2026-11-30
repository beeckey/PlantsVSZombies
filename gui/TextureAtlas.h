#ifndef PVZ_GUI_TEXTUREATLAS_H
#define PVZ_GUI_TEXTUREATLAS_H

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>

#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace gui {

// One frame of an animation: on which texture page, and where on it.
struct Frame {
    int page = 0;
    sf::IntRect rect;
};

// One animation of the sprite pack, e.g. "zombie_basic/walk" (see assets/pvz_sprite_pack/README.md).
struct AnimationClip {
    std::vector<Frame> frames;
    float fps = 0.0f;               // 0 for a single image: it always shows its first frame
    bool loop = false;
    sf::Vector2f origin;            // the anchor point inside the frame, in pixels
    float groundDistance = 0.0f;    // walking animations only: pixels the feet move per play-through
};

// Every sprite of the game: the texture pages and every animation of pvz_atlas.json, loaded once at the
// start (in the GameContext) and shared by every view.
class TextureAtlas {
public:
    // Reads the JSON file and loads every page (the PNG files next to it). Throws a logic::ConfigError with
    // the file and key when the JSON is missing, broken or incomplete, or a page can't be loaded.
    void load(const std::string& jsonPath);

    // The animation with this name ("zombie_basic/walk"). Throws a logic::ConfigError when it doesn't exist
    // (a typo in a view), so it is noticed at once instead of drawing nothing.
    [[nodiscard]] const AnimationClip& getClip(std::string_view name) const;
    [[nodiscard]] const sf::Texture& getPage(int page) const;

private:
    std::string path;
    std::vector<sf::Texture> pages;
    std::map<std::string, AnimationClip, std::less<>> clips;

};

} // namespace gui

#endif // PVZ_GUI_TEXTUREATLAS_H
