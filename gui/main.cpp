#include <SFML/Graphics.hpp>

int main() {
    sf::RenderWindow window(sf::VideoMode({800, 600}), "Plants V.S. Zombies");

    while (window.isOpen()) {
        // Haal één voor één alle events op (klikken, toetsen, sluiten, ...)
        // pollEvent geeft een std::optional terug: leeg als er geen events meer zijn
        while (const std::optional event = window.pollEvent())
            // Check of het event "venster sluiten" is (op het rode kruisje klikken)
                if (event->is<sf::Event::Closed>())
                    // Sluit het venster, waardoor de while-lus stopt
                        window.close();

        // Wis het venster en vul het met groen
        window.clear(sf::Color::Green);

        // Toon wat getekend werd op het scherm
        window.display();
    }
}