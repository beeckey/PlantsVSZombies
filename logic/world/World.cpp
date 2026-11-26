#include "logic/world/World.h"

namespace logic {

World::World(std::shared_ptr<const Stats> stats, const LevelConfig& level, std::shared_ptr<AbstractFactory> factory)
    : stats{std::move(stats)}, level{level}, factory{std::move(factory)} {
    for (int lane = 0; lane < ROWS; ++lane) {
        lawnMowers.push_back(this -> factory->createLawnMower(lane));
    }
}

void World::addObserverToAll(const std::shared_ptr<Observer>& observer) {
    addObserver(observer);
    entityObservers.push_back(observer);
    for (const std::unique_ptr<LawnMower>& mower : lawnMowers) {
        mower -> addObserver(observer);
    }
}

void World::attachObservers(EntityModel& entity) const {
    for (const std::weak_ptr<Observer>& observer : entityObservers) {
        if (std::shared_ptr<Observer> locked = observer.lock()) { //observer still exists
            entity.addObserver(locked);
        }
    }
}

int World::getTick() const {
    return tick;
}

} // namespace logic
