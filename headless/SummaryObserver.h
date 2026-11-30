#ifndef PVZ_HEADLESS_SUMMARYOBSERVER_H
#define PVZ_HEADLESS_SUMMARYOBSERVER_H

#include "logic/core/Event.h"
#include "logic/core/Observer.h"
#include "logic/core/Types.h"

#include <map>
#include <ostream>
#include <vector>

namespace logic {
class World;
class Score;
} // namespace logic

namespace headless {

// Counts during the level what the summary needs and the World doesn't keep: the zombies killed per type
// (by anything, mowers too) and the lanes of the mowers that were used. At the end it prints the summary
// of the assignment; result, ticks and sun come from the World, the score from the Score.
class SummaryObserver final : public logic::Observer {
public:
    void onEvent(const logic::Event& event) override;

    // The summary, one "key: value" per line, exactly in the format of the assignment:
    // result, ticks, score, sun, one "killed <Zombie>" line per zombie type (in the order of the table,
    // also when 0), and lawn_mowers_used (the lanes from low to high, or "none").
    void print(std::ostream& out, const logic::World& world, const logic::Score& score) const;

private:
    std::map<logic::ZombieType, int> kills;
    std::vector<int>lanesOfUsedMowers;
};

} // namespace headless

#endif // PVZ_HEADLESS_SUMMARYOBSERVER_H
