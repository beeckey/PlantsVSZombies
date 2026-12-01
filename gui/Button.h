#ifndef PVZ_GUI_BUTTON_H
#define PVZ_GUI_BUTTON_H

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Vector2.hpp>

#include <string>

namespace gui {

// A clickable rectangle with a label, drawn with SFML shapes (the sprite pack has no menu buttons).
// It only draws itself and says whether a pixel is on it; the state decides what a click does.
class Button {
public:
    Button(sf::FloatRect bounds, std::string label);

    // True when the pixel (a mouse click) lies on the button.
    [[nodiscard]] bool contains(sf::Vector2f pixel) const;
    // A filled rectangle with the label in the middle.
    void draw(sf::RenderWindow& window, const sf::Font& font) const;

private:
    sf::FloatRect bounds;
    std::string label;
};

} // namespace gui

#endif // PVZ_GUI_BUTTON_H
