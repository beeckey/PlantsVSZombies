#include "logic/world/World.h"
#include "logic/util/Random.h"

namespace logic {

World::World(std::shared_ptr<const Stats> stats, const LevelConfig& level, std::shared_ptr<AbstractFactory> factory)
    : stats{std::move(stats)}, level{level}, waveSpawner{level.waves}, factory{std::move(factory)}{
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

// ONE TICK =========================================================================================

void World::update() {
    // 0. player actions      (comes with the seed bank)
    spawnWaves();           // 1.
    dropSkySun();           // 2.
    updatePlants();         // 3.
    updateProjectiles();    // 4. before the zombies: a zombie that dies now doesn't bite
    updateZombies();        // 5.
    updateSuns();           // 6.
    updateLawnMowers();     // 7.
    // 8. zombie on the left side -> mower or game over
    // 9. seed bank cooldowns
    removeDead();           // 10.
    addNewEntities();
    // 11. level cleared?
    tick += 1;
}

void World::spawnWaves() {
    for (const ZombieSpawn& spawn : waveSpawner.spawnsAt(tick)) {
        int lane = 0;
        if (spawn.lane.has_value()) {
            lane = *spawn.lane;
        }
        else {
            lane = Random::getInstance().getInt(0, ROWS - 1);
        }

        std::unique_ptr<Zombie> zombie = factory -> createZombie(spawn.type, lane);
        attachObservers(*zombie);
        Event event;
        event.type = EventType::ZombieSpawned;
        event.identifier = zombieName(spawn.type);
        event.lane = lane;
        event.x = zombie -> getPosition().x;
        event.y = zombie -> getPosition().y;
        notifyObservers(event);
        zombies.push_back(std::move(zombie));
    }
}

void World::dropSkySun() {
    if (level.skySunInterval != 0 and tick != 0 and tick % level.skySunInterval == 0) {
        float x = Random::getInstance().getFloat(-1.0f + CELL_WIDTH / 2, 1.0f - CELL_WIDTH / 2);
        int row = Random::getInstance().getInt(0, ROWS - 1);
        float landingY = Lawn::cellToWorld(Cell{row, 0}).y;
        addSun(Vec2{x, -1.0f}, landingY);
    }
}

void World::updatePlants() {
    lawn.forEachPlant([this](Plant& plant) { plant.update(*this); });
}

void World::updateProjectiles() {
    for (const std::unique_ptr<Projectile>& projectile : projectiles) {
        projectile -> update(*this);
    }
}

void World::updateZombies() {
    for (const std::unique_ptr<Zombie>& zombie : zombies) {
        zombie -> update(*this);
    }
}

void World::updateSuns() {
    for (const std::unique_ptr<Sun>& sun : suns) {
        sun -> update(*this);
    }
}

void World::updateLawnMowers() {
    for (const std::unique_ptr<LawnMower>& mower : lawnMowers) {
        mower -> update(*this);
    }
}

void World::removeDead() {
    std::erase_if(zombies, [](const std::unique_ptr<Zombie>& zombie){return zombie -> isDead();});
    std::erase_if(projectiles, [](const std::unique_ptr<Projectile>& projectile){return projectile -> isDead();});
    std::erase_if(suns, [](const std::unique_ptr<Sun>& sun){return sun -> isDead();});
    std::erase_if(lawnMowers, [](const std::unique_ptr<LawnMower>& lawnmower){return lawnmower -> isDead();});

    for (int row = 0; row < ROWS; row++) {
        for (int column = 0; column < COLUMNS; column++) {
            const Cell cell{row, column};
            Plant* plant = lawn.plantAt(cell);
            if (plant != nullptr and plant -> isDead()) {
                lawn.remove(cell);
            }
        }
    }
}

// WORLDCONTEXT =======================================================================================

Plant* World::plantInFrontOf(const Zombie& zombie) {
    for (int column = COLUMNS - 1; column >= 0; --column) {
        Plant* plant = lawn.plantAt(Cell{zombie.getLane(), column});
        if (plant != nullptr and !plant->isDead() and plant->getHitbox().intersects(zombie.getHitbox())) {
            return plant;
        }
    }
    return nullptr;
}

void World::explode(Cell center, int radius) {
    for (const std::unique_ptr<Zombie>& zombie : zombies) {
        std::optional<Cell> cell = Lawn::worldToCell(zombie -> getPosition());
        if (cell and std::abs(cell -> row - center.row ) <= radius and
            std::abs(cell -> column - center.column) <= radius and !zombie->isDead() ) {
            zombie -> kill(DeathCause::Explosion);
        }
    }
}

void World::spawnSun(Vec2 position) { //used for sunflower lol
    addSun(position, position.y);
}

bool World::hasZombieAhead(int lane, float x) {
    for (const std::unique_ptr<Zombie>& zombie : zombies) {
        if (!zombie -> isDead() and zombie -> getLane() == lane and zombie -> getPosition().x > x and
            zombie -> getHitbox().left() < 1.0f) {
            return true;
        }
    }
    return false;
}

void World::spawnProjectile(const Shot& shot) {
    std::unique_ptr<Projectile> projectile = factory -> createProjectile(shot);
    attachObservers(*projectile);
    pendingProjectiles.push_back(std::move(projectile));
}

Zombie* World::zombieHitBy(const Projectile& projectile) {
    Zombie* hit = nullptr;
    for (const std::unique_ptr<Zombie>& zombie : zombies) {
        if (zombie->isDead() or zombie->getLane() != projectile.getLane()
            or !zombie->getHitbox().intersects(projectile.getHitbox())) {
            continue;
            }
        if (hit == nullptr or zombie->getPosition().x < hit->getPosition().x) {
            hit = zombie.get();
        }
    }
    return hit;
}

Plant* World::plantPassedBy(const Projectile& projectile) {
    for (int column = COLUMNS - 1; column >= 0; --column) {
        Plant* plant = lawn.plantAt(Cell{projectile.getLane(), column});
        if (plant != nullptr and !plant->isDead() and plant->getHitbox().intersects(projectile.getHitbox())) {
            return plant;
        }
    }
    return nullptr;
}

std::vector<Zombie*> World::zombiesHitBy(const LawnMower& mower) {
    int lane = mower.getLane();
    std::vector<Zombie*> hitZombies;
    for (const std::unique_ptr<Zombie>& zombie : zombies) {
        if (zombie -> isDead()){continue;}
        if (zombie -> getLane() == lane and
            zombie -> getHitbox().intersects(mower.getHitbox())) {
            hitZombies.push_back(zombie.get());
        }
    }
    return hitZombies;
}

// PRIVATE HELPERS ====================================================================================

void World::addSun(Vec2 position, float landingY) {
    std::unique_ptr<Sun> sun = factory -> createSun(nextSunId, position, landingY);
    attachObservers(*sun );
    pendingSuns.push_back(std::move(sun));
    Event event;
    event.type = EventType::SunCreated;
    event.identifier = "Sun";
    event.entityId = nextSunId;
    event.x = position.x;
    event.y = position.y;
    notifyObservers(event);
    nextSunId ++;
}

void World::addNewEntities() {
    for (std::unique_ptr<Projectile>& projectile : pendingProjectiles) {
        projectiles.push_back(std::move(projectile));
    }
    for (std::unique_ptr<Sun>& sun : pendingSuns) {
        suns.push_back(std::move(sun));
    }
    pendingProjectiles.clear(), pendingSuns.clear();
}

int World::getTick() const {
    return tick;
}

} // namespace logic
