#ifndef PVZ_LOGIC_WORLD_WORLD_H
#define PVZ_LOGIC_WORLD_WORLD_H

#include "logic/config/LevelConfig.h"
#include "logic/config/Stats.h"
#include "logic/core/Subject.h"
#include "logic/factory/AbstractFactory.h"
#include "logic/model/LawnMower.h"
#include "logic/model/Projectile.h"
#include "logic/model/Sun.h"
#include "logic/model/Zombie.h"
#include "logic/world/Lawn.h"

#include <memory>
#include <vector>

namespace logic {

// One level being played. The World owns every entity (the plants through the Lawn), runs the ticks
// in a fixed order and resolves how entities meet. It makes entities only through the AbstractFactory,
// so it never knows about views. It is a Subject itself, for the events of the level as a whole.
// A new World is made for every level.
class World : public Subject {
public:
    World(std::shared_ptr<const Stats> stats, const LevelConfig& level, std::shared_ptr<AbstractFactory> factory);

    // For observers that want to hear everything (Score, trace): the World itself and every entity
    // it makes from now on. (Views don't come here: the factory attaches those.)
    // Call it right after making the World, before the first update: then the mowers (made in the
    // constructor) are the only entities that already exist.
    void addObserverToAll(const std::shared_ptr<Observer>& observer);

    [[nodiscard]] int getTick() const;

private:
    // Gives a new entity every observer of addObserverToAll. Called once for every entity the World makes.
    void attachObservers(EntityModel& entity) const;

    std::shared_ptr<const Stats> stats;
    LevelConfig level;
    std::shared_ptr<AbstractFactory> factory;
    Lawn lawn;
    std::vector<std::unique_ptr<Zombie>> zombies;
    std::vector<std::unique_ptr<Sun>> suns;
    std::vector<std::unique_ptr<Projectile>> projectiles;
    std::vector<std::unique_ptr<LawnMower>> lawnMowers;
    std::vector<std::weak_ptr<Observer>> entityObservers;
    int tick = 0;

};

} // namespace logic

#endif // PVZ_LOGIC_WORLD_WORLD_H
