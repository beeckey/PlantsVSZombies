#ifndef PVZ_GUI_STATES_STATE_H
#define PVZ_GUI_STATES_STATE_H

#include <SFML/Window/Event.hpp>

namespace gui {

class StateManager;
struct GameContext;

// One screen of the game (State pattern): the menu, a level, the pause menu, ... The StateManager keeps
// them on a stack and only the top one gets the input and the time; every state on the stack is drawn,
// bottom first, so the pause menu is drawn over the level. A state decides itself when to switch, by asking
// the manager (push / pop / replace / reset); the manager never knows which concrete states exist.
class State {
public:
    State(StateManager& manager, GameContext& context);
    virtual ~State() = default;

    // A state is never copied or moved: the manager owns it through a unique_ptr.
    State(const State&) = delete;
    State& operator=(const State&) = delete;
    State(State&&) = delete;
    State& operator=(State&&) = delete;

    // A mouse click, a key, ... (only for the state on top).
    virtual void handleEvent(const sf::Event& event) = 0;
    // One logic step of 1/60 s; the Game calls it as many times as the real time asks for. Only a level
    // has logic, so by default it does nothing.
    virtual void tick();
    // Once per frame, with the real seconds since the last frame: animations (only for the state on top).
    virtual void update(float dt) = 0;
    // Draws the state on the window (every state on the stack, bottom first).
    virtual void render() = 0; //pure virtual

protected:
    StateManager& manager;
    GameContext& context;
};

} // namespace gui

#endif // PVZ_GUI_STATES_STATE_H
