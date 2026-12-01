#include "gui/StateManager.h"

namespace gui {

void StateManager::push(std::unique_ptr<State> state) {
    pending.push_back(PendingChange{ChangeType::Push, std::move(state)});
}

void StateManager::pop() {
    pending.push_back(PendingChange{ChangeType::Pop, nullptr});
}

void StateManager::replace(std::unique_ptr<State> state) {
    pending.push_back(PendingChange{ChangeType::Replace, std::move(state)});
}

void StateManager::reset(std::unique_ptr<State> state) {
    pending.push_back(PendingChange{ChangeType::Reset, std::move(state)});
}

void StateManager::handleEvent(const sf::Event& event) {
    if (!stack.empty()) {
        stack.back() -> handleEvent(event);
    }
}

void StateManager::tick(){
    if (!stack.empty()) { stack.back() -> tick(); }
}

void StateManager::update(float dt) {
    if (!stack.empty()) { stack.back() -> update(dt); }
}

void StateManager::render() {
    for (const std::unique_ptr<State>& state : stack) {state -> render();}
}

void StateManager::applyPending() {
    for (PendingChange& change : pending) {
        switch (change.type) {
            case ChangeType::Push:    stack.push_back(std::move(change.state)); break;
            case ChangeType::Pop:     if (!stack.empty()) { stack.pop_back(); } break;
            case ChangeType::Replace: // pop_back (als niet leeg), dan push_back
                if (!stack.empty()){ stack.pop_back(); }
                stack.push_back(std::move(change.state));
                break;
            case ChangeType::Reset:   // stack.clear(), dan push_back
                stack.clear();
                stack.push_back(std::move(change.state));
                break;
            default:
                break;
        }
    }
    pending.clear();
}

bool StateManager::isEmpty() const {
    return stack.empty();
}

} // namespace gui
