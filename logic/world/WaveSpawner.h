#ifndef PVZ_LOGIC_WORLD_WAVESPAWNER_H
#define PVZ_LOGIC_WORLD_WAVESPAWNER_H

#include "logic/config/LevelConfig.h"

#include <cstddef>
#include <vector>

namespace logic {

// Knows the waves of a level and which of them have already come. It only says WHICH zombies enter
// at a tick; the World picks a random lane where needed and makes them through the factory.
class WaveSpawner {
public:
    explicit WaveSpawner(std::vector<Wave> waves);

    // The zombies of every wave whose time has come (time <= tick) and that hasn't come yet, in the
    // order of the file. Several waves at the same tick all come at once. Every wave comes only once.
    [[nodiscard]] std::vector<ZombieSpawn> spawnsAt(int tick);

    // True once every wave has come (the level is cleared when, on top of that, every zombie is dead).
    [[nodiscard]] bool isFinished() const;

private:
    std::vector<Wave> waves;
    std::size_t nextWave = 0; //size_t is biggest size possible int (no overflow issues)
};

} // namespace logic

#endif // PVZ_LOGIC_WORLD_WAVESPAWNER_H
