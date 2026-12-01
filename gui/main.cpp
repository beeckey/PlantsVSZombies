#include "gui/Game.h"
#include "logic/errors/PvzError.h"

#include <iostream>

// The graphical game. Run it from the project root (it reads config/, levels/ and assets/).
int main() {
    try {
        gui::Game game;
        game.run();
        return 0;
    } catch (const logic::PvzError& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
