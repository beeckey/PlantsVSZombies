#include "logic/world/WaveSpawner.h"

namespace logic {

WaveSpawner::WaveSpawner(std::vector<Wave> waves) : waves{std::move(waves)}{
}

std::vector<ZombieSpawn> WaveSpawner::spawnsAt(int tick) {
    std::vector<ZombieSpawn> spawns;
    while (nextWave < waves.size() and waves[nextWave].time <= tick) {
        for (const ZombieSpawn& spawn : waves[nextWave].zombies) {
            spawns.push_back(spawn);
        }
        nextWave ++;
    }
    return spawns;
}

bool WaveSpawner::isFinished() const {
    return nextWave == waves.size();
}

} // namespace logic
