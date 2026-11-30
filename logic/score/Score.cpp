#include "logic/score/Score.h"

namespace logic {

Score::Score(std::shared_ptr<const Stats> stats) : stats{std::move(stats)} {
}

void Score::onEvent(const Event& event) {
    switch (event.type) {
        case EventType::Died:
            onDied(event);
            break;
        case EventType::SunCollected:
            points += stats -> score.sunCollected;
            break;
        case EventType::LevelCleared:
            points += stats->score.levelCleared + event.value * stats->score.unusedLawnMower;
            break;
        case EventType::MowerTriggered:
            points += stats -> score.lawnMowerTriggered;
            break;
        default:
            break;
    }
}

void Score::onDied(const Event& event) {
    if (event.cause == DeathCause::LawnMower){return;}
    std::optional<ZombieType> type = zombieTypeFromName(event.identifier);
    if (!type){return;}
    points += stats -> zombies.at(*type).reward;
}

int Score::getScore() const {
    return points;
}

} // namespace logic
