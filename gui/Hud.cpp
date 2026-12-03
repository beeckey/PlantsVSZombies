#include "gui/Hud.h"
#include "logic/world/SeedBank.h"
#include "logic/world/World.h"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>
#include <cctype>
#include <string>

namespace gui {
namespace {

    // "PotatoMine" -> "potatomine": the folder names of the sprite pack are the plant names in lower case.
    std::string lowerCase(std::string_view name) {
        std::string result{name};
        for (char& letter : result) {
            letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
        }
        return result;
    }

} // namespace

Hud::Hud(const TextureAtlas& atlas, const sf::Font& font) : atlas{atlas}, font{font} {
}

void Hud::draw(sf::RenderWindow& window, const logic::World& world, const LevelInput& input, int score) const {
    const logic::SeedBank& bank = world.getSeedBank();

    // 1. the seed bank and the sun counter
    drawImage(window, "ui/seedbank", {10.0f, 0.0f});
    sf::Text sun{font, std::to_string(bank.getSun()), 20};
    sun.setFillColor(sf::Color::Black);
    const sf::FloatRect sunBounds = sun.getLocalBounds();
    sun.setOrigin(sunBounds.position + sunBounds.size / 2.0f);
    sun.setPosition({49.0f, 68.0f + 4.0f});
    window.draw(sun);

    // 2 + 3. every packet
    const std::vector<logic::SeedPacket>& packets = bank.getPackets();
    for (std::size_t i = 0; i < packets.size(); ++i) {
        const logic::SeedPacket& packet = packets[i];
        sf::Vector2f topLeft = packetBounds(i).position;
        const std::optional<Tool>& selected = input.getSelected();
        if (selected and !selected->shovel and selected->plant == packet.plantType) {
            topLeft.y -= 5.0f;                                   // the selected packet is lifted
        }
        drawImage(window, "ui/packet_" + lowerCase(logic::plantName(packet.plantType)), topLeft);

        sf::Text cost{font, std::to_string(packet.cost), 13};
        cost.setFillColor(sf::Color::Black);
        cost.setPosition({topLeft.x + 6.0f, topLeft.y + 54.0f});
        window.draw(cost);

        if (bank.getSun() < packet.cost) {                       // too expensive: grey
            sf::RectangleShape grey{{50.0f, 70.0f}};
            grey.setPosition(topLeft);
            grey.setFillColor(sf::Color{0, 0, 0, 120});          // the 4th number: how see-through (0-255)
            window.draw(grey);
        }
        if (packet.ticksUntilReady > 0) {                        // recharging: dark from the top
            const float part = static_cast<float>(packet.ticksUntilReady) / static_cast<float>(packet.cooldown);
            sf::RectangleShape dark{{50.0f, 70.0f * part}};
            dark.setPosition(topLeft);
            dark.setFillColor(sf::Color{0, 0, 0, 160});
            window.draw(dark);
        }
    }

    // 4. the shovel
    drawImage(window, "ui/shovelbank", shovelBounds().position);
    sf::Vector2f shovelPosition = shovelBounds().position;
    const std::optional<Tool>& selected = input.getSelected();
    if (selected and selected->shovel) {
        shovelPosition.y -= 5.0f;                    // lifted when it is in hand
    }
    drawImage(window, "ui/shovel", shovelPosition);

    // 5. the progress bar: the top half of the image is the empty bar, the bottom half the full one
    const Frame& meter = atlas.getClip("ui/flagmeter").frames.at(0);
    sf::IntRect empty = meter.rect;
    empty.size.y /= 2;                                                       // the top half
    sf::IntRect full = empty;
    full.position.y += empty.size.y;                                         // the bottom half...
    full.size.x = static_cast<int>(static_cast<float>(empty.size.x) * world.getProgress());   // ...only this far

    sf::Sprite emptyBar{atlas.getPage(meter.page), empty};
    emptyBar.setPosition({620.0f, 25.0f});
    window.draw(emptyBar);
    sf::Sprite fullBar{atlas.getPage(meter.page), full};
    fullBar.setPosition({620.0f, 25.0f});                                    // on top of the empty one
    window.draw(fullBar);

    // 6. draw score in HUD
    sf::Text scoreText{font, "Score: " + std::to_string(score), 18};
    scoreText.setPosition({640.0f, 50.0f});
    window.draw(scoreText);
}

std::optional<logic::PlantType> Hud::packetAt(sf::Vector2f pixel, const logic::World& world) const {
    const std::vector<logic::SeedPacket>& packets = world.getSeedBank().getPackets();
    for (std::size_t i = 0; i < packets.size(); i++) {
        if (packetBounds(i).contains(pixel)) { return packets[i].plantType; }
    }
    return std::nullopt;
}

bool Hud::isOnShovel(sf::Vector2f pixel) const {
    return shovelBounds().contains(pixel);
}

sf::FloatRect Hud::packetBounds(std::size_t index) {
    return {{90.0f + 52.0f * static_cast<float>(index), 8.0f}, {50.0f, 70.0f}};
}

sf::FloatRect Hud::shovelBounds() {
    return {{470.0f, 4.0f}, {70.0f, 72.0f}};
}

void Hud::drawImage(sf::RenderWindow& window, std::string_view name, sf::Vector2f topLeft) const {
    //animation of 1 frame -> sprite, upper left corner in topLeft, helperfunction
    const Frame& frame = atlas.getClip(name).frames.at(0);
    sf::Sprite sprite{atlas.getPage(frame.page), frame.rect};
    sprite.setPosition(topLeft);
    window.draw(sprite);
}

} // namespace gui
