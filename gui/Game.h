#ifndef PVZ_GUI_GAME_H
#define PVZ_GUI_GAME_H

#include "gui/GameContext.h"
#include "gui/StateManager.h"

#include <SFML/Graphics/RenderWindow.hpp>

namespace gui {

// Sets up everything that isn't game logic: the window, the shared GameContext (stats, atlas, font,
// highscores) and the StateManager with the MenuState, and runs the game loop.
class Game {
public:
    // Opens the window and loads the files. Throws a logic::PvzError (a ConfigError) when a file is wrong.
    Game();

    // The game loop, until the window is closed or no state is left. Every frame:
    // 1. the real seconds since the last frame (Stopwatch::lap), added to an accumulator;
    // 2. as many logic ticks of 1/60 s as fit in the accumulator (the logic never sees the real time);
    // 3. the events, 4. update(dt) for the animations, 5. drawing, 6. the pending state changes.
    void run();

private:
    // The window first: the context holds a reference to it, and members are made in this order.
    sf::RenderWindow window;
    GameContext context;
    StateManager states;
    // Whether the left mouse button was down in the previous frame, to see the moment a click starts.
    bool mouseWasDown = false;
};

} // namespace gui

#endif // PVZ_GUI_GAME_H
