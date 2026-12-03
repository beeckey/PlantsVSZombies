#ifndef PVZ_GUI_HUD_H
#define PVZ_GUI_HUD_H

#include "gui/LevelInput.h"
#include "gui/TextureAtlas.h"
#include "logic/core/Types.h"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderWindow.hpp>

#include <cstddef>
#include <optional>
#include <string_view>

namespace logic {
class World;
} // namespace logic

namespace gui {

// The bar at the top (y 0-80, above the lawn): the seed bank with the sun counter and one packet per plant of the
// level, the shovel, and the progress bar of the level. It only draws what the World says and says what a click
// in the bar is; the LevelInput decides what to do with it.
class Hud {
public:
    Hud(const TextureAtlas& atlas, const sf::Font& font);

    // A packet that is recharging is darkened from the top as far as it still has to recharge; one the player
    // can't afford is grey; the selected packet (or shovel) is lifted a bit.
    // score: the score of the game so far (the Score lives outside the World), shown under the progress bar.
    void draw(sf::RenderWindow& window, const logic::World& world, const LevelInput& input, int score) const;

    // Which packet lies at this pixel, or nothing.
    [[nodiscard]] std::optional<logic::PlantType> packetAt(sf::Vector2f pixel, const logic::World& world) const;
    // True when this pixel lies on the shovel.
    [[nodiscard]] bool isOnShovel(sf::Vector2f pixel) const;

private:
    // Where the i-th packet is drawn: right of the sun counter in the seed bank, 52 px apart, 50 x 70.
    [[nodiscard]] static sf::FloatRect packetBounds(std::size_t index);
    // Where the shovel bank is drawn: right of the seed bank.
    [[nodiscard]] static sf::FloatRect shovelBounds();
    // Draws a single image of the atlas ("ui/sunbank") with its top-left corner at this pixel.
    void drawImage(sf::RenderWindow& window, std::string_view name, sf::Vector2f topLeft) const;

    const TextureAtlas& atlas;
    const sf::Font& font;
};

} // namespace gui

#endif // PVZ_GUI_HUD_H
