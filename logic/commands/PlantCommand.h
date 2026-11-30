#ifndef PVZ_LOGIC_COMMANDS_PLANTCOMMAND_H
#define PVZ_LOGIC_COMMANDS_PLANTCOMMAND_H

#include "logic/commands/Command.h"
#include "logic/core/Types.h"

namespace logic {

// The action "plant": calls world.plant(type, cell).
class PlantCommand final : public Command {
public:
    PlantCommand(PlantType type, Cell cell);

    void execute(World& world) const override;

private:
    Cell cell;
    PlantType type = PlantType::Sunflower;
};

} // namespace logic

#endif // PVZ_LOGIC_COMMANDS_PLANTCOMMAND_H
