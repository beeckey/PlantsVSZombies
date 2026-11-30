#ifndef PVZ_LOGIC_COMMANDS_COMMAND_H
#define PVZ_LOGIC_COMMANDS_COMMAND_H

namespace logic {

class World;

// One action of the player, as an object (Command pattern). The GUI (a click) and the replay (a line)
// both make Commands, so both go through exactly the same code to change the World.
class Command {
public:
    virtual ~Command() = default;

    // Does the action. Throws an InvalidActionError (and changes nothing) when the game doesn't allow it.
    virtual void execute(World& world) const = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_COMMANDS_COMMAND_H
