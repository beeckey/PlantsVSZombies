#include "gui/states/State.h"

namespace gui {

State::State(StateManager& manager, GameContext& context) : manager{manager}, context{context} {
}

void State::tick() {
}

} // namespace gui
