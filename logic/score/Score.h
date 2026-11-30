#ifndef PVZ_LOGIC_SCORE_SCORE_H
#define PVZ_LOGIC_SCORE_SCORE_H

#include "logic/config/Stats.h"
#include "logic/core/Event.h"
#include "logic/core/Observer.h"

#include <memory>

namespace logic {

// Computes the score from the events it hears (Observer). It lives outside the World, because the
// score carries over from one level to the next: every new World gets it via addObserverToAll.
// Every event has its own modifier, all from the config:
// - a zombie killed by a plant (or an explosion): the reward of its type; by a mower: nothing
// - a collected sun: score.sun_collected
// - a triggered lawn mower: score.lawn_mower_triggered (a penalty, negative)
// - a cleared level: score.level_cleared + score.unused_lawn_mower for every unused mower (the event's value)
// The score may go below 0.
class Score final : public Observer {
public:
    explicit Score(std::shared_ptr<const Stats> stats);

    void onEvent(const Event& event) override;

    [[nodiscard]] int getScore() const;

private:
    // A Died event of a zombie (the identifier is a zombie name) that wasn't killed by a mower: its reward.
    // Died events of plants, peas, suns and mowers give nothing.
    void onDied(const Event& event);

    std::shared_ptr<const Stats> stats;
    int points = 0;
};

} // namespace logic

#endif // PVZ_LOGIC_SCORE_SCORE_H
