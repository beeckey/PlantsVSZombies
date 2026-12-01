#ifndef PVZ_GUI_GAMECONTEXT_H
#define PVZ_GUI_GAMECONTEXT_H

#include "gui/TextureAtlas.h"
#include "logic/config/Stats.h"
#include "logic/score/HighscoreTable.h"
#include "logic/score/Score.h"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderWindow.hpp>

#include <memory>
#include <string>
#include <vector>

namespace gui {

// Everything the states share and that lives as long as the game: made once by Game, given to every State
// by reference. The window is owned by Game (a reference here); everything else is owned by the context.
struct GameContext {
    sf::RenderWindow& window;
    std::shared_ptr<const logic::Stats> stats;
    std::shared_ptr<logic::Score> score;
    logic::HighscoreTable highscores;
    TextureAtlas atlas;
    sf::Font font;
    std::vector<std::string> levels;
};

} // namespace gui

#endif // PVZ_GUI_GAMECONTEXT_H
