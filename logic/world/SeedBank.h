#ifndef PVZ_LOGIC_WORLD_SEEDBANK_H
#define PVZ_LOGIC_WORLD_SEEDBANK_H

#include "logic/config/Stats.h"
#include "logic/core/Types.h"

#include <vector>

namespace logic {

// One seed packet in the bar at the top: which plant, what it costs, and how long it still recharges.
struct SeedPacket {
    PlantType plantType = PlantType::Sunflower;
    int cost = 0;
    int cooldown = 0;
    int ticksUntilReady = 0;
};

// The seed packets of a level and the sun the player has. It knows what may be bought, not where:
// the World checks the cell, the SeedBank checks the packet and the sun.
// Every packet starts ready (not recharging).
class SeedBank {
public:
    // One packet per available plant, in the order of the level file (= the order on screen).
    SeedBank(const std::vector<PlantType>& availablePlants, const Stats& stats, int startingSun);

    // Pays the cost and starts the cooldown. Throws an InvalidActionError (and changes nothing) when the
    // plant isn't in this level, its packet is still recharging, or there is not enough sun.
    void buy(PlantType type);

    // A collected sun: its value goes to the sun counter.
    void addSun(int amount);

    // One tick: every recharging packet counts down by 1.
    void update();

    // For the HUD (a packet that is recharging or too expensive is shown disabled) and the tests.
    [[nodiscard]] int getSun() const;
    [[nodiscard]] const std::vector<SeedPacket>& getPackets() const;
    // nullptr if the plant isn't in this level.
    [[nodiscard]] const SeedPacket* findPacket(PlantType type) const;

private:
    std::vector<SeedPacket> packets;
    int sun = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_WORLD_SEEDBANK_H
