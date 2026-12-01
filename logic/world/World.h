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
#include "logic/world/SeedBank.h"
#include "logic/world/WaveSpawner.h"
#include "logic/world/WorldContext.h"

#include <memory>
#include <optional>
#include <vector>

namespace logic {

// One level being played. The World owns every entity (the plants through the Lawn), runs the ticks
// in a fixed order and resolves how entities meet: it is the WorldContext the entities ask their questions. It makes entities only through the AbstractFactory,
// so it never knows about views. It is a Subject itself, for the events of the level as a whole.
// A new World is made for every level.
class World : public Subject, public WorldContext {
public:
    World(std::shared_ptr<const Stats> stats, const LevelConfig& level, std::shared_ptr<AbstractFactory> factory);

    // For observers that want to hear everything (Score, trace): the World itself and every entity
    // it makes from now on. (Views don't come here: the factory attaches those.)
    // Call it right after making the World, before the first update: then the mowers (made in the
    // constructor) are the only entities that already exist.
    void addObserverToAll(const std::shared_ptr<Observer>& observer);

    // PLAYER ACTIONS: called between two updates (by the GUI or the replay), so "an action at tick t"
    // happens before update() of tick t (step 0). Each one throws an InvalidActionError and changes
    // nothing when the game doesn't allow it.
    // A cell on the lawn that is free + the SeedBank allows it: the plant is made, placed and PlantPlaced is sent.
    void plant(PlantType type, Cell cell);
    // A cell on the lawn with a plant: the plant dies (Died) and is removed at once, so the cell is free again.
    void shovel(Cell cell);
    // A sun with this id that still exists: it is collected and its value goes to the sun counter.
    void collectSun(int id);

    // For the HUD: the packets and the sun counter.
    [[nodiscard]] const SeedBank& getSeedBank() const;
    // For a click on the lawn: the id of a sun that is still there whose hitbox contains this world position
    // (the one made last when several overlap: it lies on top), or nothing. A question, not an action:
    // collecting stays collectSun(id), so the GUI and the replays use the same action.
    [[nodiscard]] std::optional<int> sunAt(Vec2 position) const;

    // One tick (1/60 s) of the level, always in the same order (see World.cpp). Entities made during
    // the tick only join at the end of it; dead entities are removed at the end of it.
    void update();

    [[nodiscard]] int getTick() const;

    // THE END OF A LEVEL. Once one of them is true, update() does nothing anymore.
    // Won: every wave has come and every zombie is dead (LevelCleared was sent).
    [[nodiscard]] bool isCleared() const;
    // Lost: a zombie reached the left side of a lane whose mower was already used (it entered the house).
    [[nodiscard]] bool isLost() const;
    // For the progress bar: 0 at the start, 1 at the time of the last wave (and once cleared).
    [[nodiscard]] float getProgress() const;

    // WORLDCONTEXT: what entities ask during their update (see WorldContext.h for the exact rules).
    // Only living entities count: a dead (or dying) zombie or plant is never touched, hit or eaten.
    [[nodiscard]] Plant* plantInFrontOf(const Zombie& zombie) override;
    void explode(Cell center, int radius) override;
    void spawnSun(Vec2 position) override;
    [[nodiscard]] bool hasZombieAhead(int lane, float x) override;
    void spawnProjectile(const Shot& shot) override;
    [[nodiscard]] Zombie* zombieHitBy(const Projectile& projectile) override;
    [[nodiscard]] Plant* plantPassedBy(const Projectile& projectile) override;
    [[nodiscard]] std::vector<Zombie*> zombiesHitBy(const LawnMower& mower) override;

private:
    // THE STEPS OF ONE TICK (in update()). Sky sun, actions, ... come in the next commits.
    // The zombies of the waves whose time has come enter the lawn (ZombieSpawned). They join the
    // zombies at once: this is step 1, before any list is looped over, so they walk in this tick already.
    void spawnWaves();
    // Every skySunInterval ticks (at tick interval, 2 * interval, ...: the first one after one interval,
    // 0 = never) a sun falls from the top of the lawn at a random x and lands on a random row.
    // Like the waves, it uses the tick itself, so it needs no counter. Random draws: first the x, then the row.
    void dropSkySun();
    // Step 8: every living zombie whose centre reached the left side (x <= -1) triggers the mower of its
    // lane; if that mower was already used (triggered, or gone), the level is lost.
    void checkLeftSide();
    // Step 11 (after removeDead): every wave has come and no zombie is left -> cleared, LevelCleared is sent
    // once, with the number of unused mowers as value (for the Score's bonus).
    void checkCleared();
    // The mower of this lane that can still be triggered, or nullptr if it was already used.
    [[nodiscard]] LawnMower* unusedMowerIn(int lane) const;
    void updatePlants();
    void updateProjectiles();
    void updateZombies();
    void updateSuns();
    void updateLawnMowers();
    // Destroys every dead entity (plants from the Lawn too). Called once, near the end of the tick,
    // so nothing is destroyed while a list is looped over or while an entity is still asking about it.
    void removeDead();

    // Makes a sun with the next id (one counter for sky and Sunflower sun), gives it the observers,
    // puts it in the waiting list and sends SunCreated. Used by spawnSun now and by the sky sun later.
    void addSun(Vec2 position, float landingY);
    // Moves the entities made during this tick (waiting lists) into the real lists. Called at the end
    // of a tick, so nothing new moves in the tick it was made, and no list changes while it is looped over.
    void addNewEntities();

    // Gives a new entity every observer of addObserverToAll. Called once for every entity the World makes.
    void attachObservers(EntityModel& entity) const;

    std::shared_ptr<const Stats> stats;
    LevelConfig level;
    WaveSpawner waveSpawner;
    std::shared_ptr<AbstractFactory> factory;
    Lawn lawn;
    std::vector<std::unique_ptr<Zombie>> zombies;
    std::vector<std::unique_ptr<Sun>> suns;
    std::vector<std::unique_ptr<Projectile>> projectiles;
    std::vector<std::unique_ptr<LawnMower>> lawnMowers;
    std::vector<std::weak_ptr<Observer>> entityObservers;
    int tick = 0;
    std::vector<std::unique_ptr<Projectile>> pendingProjectiles;
    std::vector<std::unique_ptr<Sun>> pendingSuns;
    int nextSunId = 0;
    SeedBank seedBank;
    bool lost = false;
    bool cleared = false;

};

} // namespace logic

#endif // PVZ_LOGIC_WORLD_WORLD_H
