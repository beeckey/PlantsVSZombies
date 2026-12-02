#include "gui/Game.h"
#include "gui/states/MenuState.h"
#include "logic/config/ConfigLoader.h"
#include "logic/util/Random.h"
#include "logic/util/Stopwatch.h"
#include "logic/errors/ConfigError.h"
#include <SFML/Window/Mouse.hpp>

#include <random>

namespace gui {

namespace {

// One logic step: 1/60 s.
constexpr float TICK_SECONDS = 1.0f / static_cast<float>(logic::TICKS_PER_SECOND);
// At most this much real time is caught up in one frame (e.g. after dragging the window), so the game
// doesn't freeze while it does hundreds of ticks.
constexpr float MAX_FRAME_SECONDS = 0.25f;

} // namespace

Game::Game()
    : window{sf::VideoMode{{800, 600}}, "Plants vs. Zombies"},
    //font is filled in in the body cause loading can fail
      context{window, nullptr, nullptr, logic::HighscoreTable{"highscores.txt"}, TextureAtlas{}, sf::Font{},
              {"levels/level1.json", "levels/level2.json", "levels/level3.json"}} {
    window.setFramerateLimit(60);
    context.stats = std::make_shared<const logic::Stats>(logic::ConfigLoader::loadStats("config/stats.json"));
    context.atlas.load("assets/pvz_sprite_pack/pvz_atlas.json");
    if (!context.font.openFromFile("assets/fonts/LilitaOne-Regular.ttf")) {
        throw logic::ConfigError{"assets/fonts/LilitaOne-Regular.ttf", "", "cannot load the font"};
    }
    context.highscores.load();

    logic::Random::getInstance().seed(std::random_device{}());
    states.push(std::make_unique<MenuState>(states, context));
    states.applyPending();
}

void Game::run() {
    float accumulator = 0.0f;
    while (window.isOpen() and !states.isEmpty()) {
        // 1-2. the time & ticks
        float dt = logic::Stopwatch::getInstance().lap(); //e.g. 0.020s since prev. frame
        dt = std::min(dt, MAX_FRAME_SECONDS);       //cannot be more than 0.25s
        accumulator += dt;
        while (accumulator >= TICK_SECONDS) {       //as long as there is at least 1 full tick in there
            states.tick();                          //run logic
            accumulator -= TICK_SECONDS;            //tick done
        }

        // 3. the events (a left click is not taken from here, see 3b)
        while (const std::optional event = window.pollEvent()) { //while there are events
            if (event -> is<sf::Event::Closed>()) {               //close window
                window.close();
            } else if (const auto* press = event -> getIf<sf::Event::MouseButtonPressed>();
                       press != nullptr and press -> button == sf::Mouse::Button::Left) {
                // ignored: left clicks come from 3b, so a click never counts twice
            } else {
                states.handleEvent(*event);                     //do event
            }
        }

        // 3b. a left click: the button is down now and was up in the previous frame. Asked every frame
        //     instead of waiting for an event, because on macOS the click event often doesn't arrive.
        const bool mouseDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
        if (mouseDown and !mouseWasDown) {
            sf::Event::MouseButtonPressed click;
            click.button = sf::Mouse::Button::Left;
            click.position = sf::Mouse::getPosition(window);    // relative to the window
            states.handleEvent(sf::Event{click});
        }
        mouseWasDown = mouseDown;

        // 4-6. animations, draw, switch
        states.update(dt);      //animations all update with same time instance
        window.clear();         //switch prev. view
        states.render();        //draw everything in memory
        window.display();       //show everything on screen
        states.applyPending();     //e.g. change menu to level, now menu is done
    }
}
} // namespace gui
