#ifndef PVZ_LOGIC_COMMANDS_SHOVELCOMMAND_H
#define PVZ_LOGIC_COMMANDS_SHOVELCOMMAND_H

#include "logic/commands/Command.h"
#include "logic/core/Types.h"

namespace logic {

// The action "shovel": calls world.shovel(cell).
class ShovelCommand final : public Command {
public:
    explicit ShovelCommand(Cell cell);

    void execute(World& world) const override;

private:
    Cell cell;
};

} // namespace logic

#endif // PVZ_LOGIC_COMMANDS_SHOVELCOMMAND_H
