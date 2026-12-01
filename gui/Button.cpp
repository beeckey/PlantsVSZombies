#include "gui/Button.h"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>

namespace gui {

Button::Button(sf::FloatRect bounds, std::string label) : bounds{bounds},
    label{std::move(label)} {
}

bool Button::contains(sf::Vector2f pixel) const {
    return bounds.contains(pixel);
}

void Button::draw(sf::RenderWindow& window, const sf::Font& font) const {
    sf::RectangleShape shape {bounds.size}; //rectangle as big as button
    shape.setPosition(bounds.position);
    shape.setFillColor(sf::Color{80, 140, 60});
    shape.setOutlineThickness(3.0f);
    shape.setOutlineColor(sf::Color::White);
    window.draw(shape);

    sf::Text text{font, label, 28};
    const sf::FloatRect textBounds = text.getLocalBounds();
    text.setOrigin(textBounds.position + textBounds.size / 2.0f); //which point of text at setPosition
    text.setPosition(bounds.position + bounds.size /2.0f);
    window.draw(text);
}

} // namespace gui
