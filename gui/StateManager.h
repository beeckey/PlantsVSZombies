#ifndef PVZ_GUI_STATEMANAGER_H
#define PVZ_GUI_STATEMANAGER_H

#include "gui/states/State.h"

#include <memory>
#include <vector>

namespace gui {

// The stack of states. push puts a new state on top (pause), pop removes the top one (continue), replace
// swaps the top one (menu -> level), reset empties the stack and starts again with one state (back home).
// A state asks for these changes from inside its own handleEvent/update; destroying it right then would
// destroy the object that is still running. So every change is only remembered (pending) and done in
// applyPending(), which the Game calls at the end of every frame.
class StateManager {
public:
    void push(std::unique_ptr<State> state);
    void pop();
    void replace(std::unique_ptr<State> state);
    void reset(std::unique_ptr<State> state);

    // Only the top state gets the input, the ticks and the time; every state is drawn, bottom first.
    void handleEvent(const sf::Event& event);
    void tick();
    void update(float dt);
    void render();

    // Does the remembered changes, in the order they were asked.
    void applyPending();
    // True when there is no state left (then the game stops).
    [[nodiscard]] bool isEmpty() const;

private:
    enum class ChangeType { Push, Pop, Replace, Reset };
    // One remembered change; state is empty for a pop.
    struct PendingChange {
        ChangeType type = ChangeType::Push;
        std::unique_ptr<State> state;
    };

    std::vector<std::unique_ptr<State>> stack;
    std::vector<PendingChange> pending;
};

} // namespace gui

#endif // PVZ_GUI_STATEMANAGER_H
