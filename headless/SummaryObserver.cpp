#include "headless/SummaryObserver.h"
#include "logic/score/Score.h"
#include "logic/world/World.h"

#include <algorithm>

namespace headless {

void SummaryObserver::onEvent(const logic::Event& event) {
    if (event.type == logic::EventType::Died) {
        std::optional<logic::ZombieType> type = logic::zombieTypeFromName(event.identifier);
        if (type) {                          // it was a zombie
            kills[*type]++;                  // every cause counts (also mower)
        }
    }
    if (event.type == logic::EventType::MowerTriggered) {
        lanesOfUsedMowers.push_back(event.lane);
    }
}

void SummaryObserver::print(std::ostream& out, const logic::World& world, const logic::Score& score) const {
    out << "result: " << (world.isCleared() ? "won" : "lost") << '\n';
    out << "ticks: " << world.getTick() << '\n';
    out << "score: " << score.getScore() << '\n';
    out << "sun: " << world.getSeedBank().getSun() << '\n';

    for (const logic::ZombieName& entry : logic::zombieNames) {
        int count = 0;
        if (kills.contains(entry.type)){count = kills.at(entry.type);}
        out << "killed " << entry.name << ": " << count << '\n';
    }

    out << "lawn_mowers_used:";
    if (lanesOfUsedMowers.empty()) {
        out << " none";
    }
    else {
        std::vector<int> lanes = lanesOfUsedMowers;       //copy, cause print is const
        std::sort(lanes.begin(), lanes.end());       // 4 1 -> 1 4
        for (int lane : lanes) {
            out << ' ' << lane;
        }
    }
    out << '\n';
}

} // namespace headless
