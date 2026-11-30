#ifndef PVZ_LOGIC_COMMANDS_COLLECTSUNCOMMAND_H
#define PVZ_LOGIC_COMMANDS_COLLECTSUNCOMMAND_H

#include "logic/commands/Command.h"
#include "logic/core/Types.h"

namespace logic {

// The action "collect_sun": calls world.collectSun(id).
class CollectSunCommand final : public Command {
public:
    explicit CollectSunCommand(int id);

    void execute(World& world) const override;

private:
    int id = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_COMMANDS_COLLECTSUNCOMMAND_H
