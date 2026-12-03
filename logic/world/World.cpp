#include "logic/world/World.h"
#include "logic/util/Random.h"
#include "logic/errors/InvalidActionError.h"

namespace logic {

World::World(std::shared_ptr<const Stats> stats, const LevelConfig& level, std::shared_ptr<AbstractFactory> factory)
    : stats{std::move(stats)}, level{level}, waveSpawner{level.waves}, factory{std::move(factory)},
    seedBank{level.availablePlants, *this->stats, level.startingSun}{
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

// PLAYER ACTIONS ===================================================================================

void World::plant(PlantType type, Cell cell) {
    const std::string where = "cell (" + std::to_string(cell.row) + ", " + std::to_string(cell.column) + ")";
    if (!Lawn::isInside(cell)){throw InvalidActionError{where + " is outside the lawn"};}
    if (lawn.plantAt(cell) != nullptr){throw InvalidActionError{where + " is already taken"};}
    seedBank.buy(type);
    std::unique_ptr<Plant> plant = factory -> createPlant(type, cell);
    attachObservers(*plant);

    Event plantPlacedEvent;
    plantPlacedEvent.identifier = plantName(type);
    plantPlacedEvent.type = EventType::PlantPlaced;
    plantPlacedEvent.lane = cell.row;
    plantPlacedEvent.column = cell.column;
    plantPlacedEvent.x = plant -> getPosition().x;
    plantPlacedEvent.y = plant -> getPosition().y;
    notifyObservers(plantPlacedEvent);

    lawn.place(cell, std::move(plant));
}

void World::shovel(Cell cell) {
    const std::string where = "cell (" + std::to_string(cell.row) + ", " + std::to_string(cell.column) + ")";
    if (!Lawn::isInside(cell)){throw InvalidActionError{where + " is outside the lawn"};}
    Plant* plant = lawn.plantAt(cell);
    if (lawn.plantAt(cell) == nullptr){throw InvalidActionError{"there is no plant in " + where};}
    plant -> kill();
    lawn.remove(cell);
}

void World::collectSun(int id) {
    Sun* found = nullptr;
    for (const std::unique_ptr<Sun>& sun : suns) {
        if (sun -> getId() == id and !sun -> isDead()){found = sun.get();}
    }
    if (found == nullptr){throw InvalidActionError{"sun " + std::to_string(id) + " does not exist"};}
    seedBank.addSun(found -> getValue());
    found -> collect();
}

std::optional<int> World::sunAt(Vec2 position) const {
    std::optional<int> found;
    for (const std::unique_ptr<Sun>& sun : suns) {
        const Rect hitbox = sun -> getHitbox();
        if (!sun -> isDead() and position.x >= hitbox.left() and position.x <= hitbox.right()
            and position.y >= hitbox.top() and position.y <= hitbox.bottom()) {
            found = sun->getId();          // keep going: the last one lies on top
            }
    }
    return found;
}

const SeedBank& World::getSeedBank() const {
    return seedBank;
}

// ONE TICK =========================================================================================

void World::update() {
    if (cleared or lost){return;}
    // 0. player actions: plant / shovel / collectSun are called before update()
    spawnWaves();           // 1.
    dropSkySun();           // 2.
    updatePlants();         // 3.
    updateProjectiles();    // 4. before the zombies: a zombie that dies now doesn't bite
    updateZombies();        // 5.
    updateSuns();           // 6.
    updateLawnMowers();     // 7.
    checkLeftSide();        // 8.
    seedBank.update();      //9.
    removeDead();           // 10.
    addNewEntities();
    checkCleared();         // 11.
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

void World::checkLeftSide() {
for (const std::unique_ptr<Zombie>& zombie : zombies) {
    if (zombie -> isDead() or zombie -> getPosition().x > -1.0f) {
        continue;
    }

    // is the mower of this lane already driving? Then it gets this zombie too: nothing to do
    bool mowerDriving = false;
    for (const std::unique_ptr<LawnMower>& mower : lawnMowers) {
        if (mower->getLane() == zombie->getLane() and mower->isTriggered() and !mower->isDead()) {
            mowerDriving = true;
        }
    }
    if (mowerDriving) {
        continue;
    }

    LawnMower* mower = unusedMowerIn(zombie -> getLane());
    if (mower != nullptr) {
        mower -> trigger();
    }
    else{lost = true;}
    }
}

void World::checkCleared() {
    if (!cleared and waveSpawner.isFinished() and zombies.empty()){
        cleared = true;

        int unusedMowers = 0;
        for (const std::unique_ptr<LawnMower>& mower : lawnMowers) {
            if (!mower->isTriggered()) { unusedMowers++; }
        }

        Event event;
        event.value = unusedMowers;
        event.type = EventType::LevelCleared;
        notifyObservers(event);
    }
}

LawnMower* World::unusedMowerIn(int lane) const {
    for (const std::unique_ptr<LawnMower>& mower : lawnMowers) {
        if (mower -> getLane() == lane and !mower -> isTriggered() and !mower -> isDead()) {
            return mower.get();
        }
    }
    return nullptr;
}

bool World::isCleared() const {
    return cleared;
}

bool World::isLost() const {
    return lost;
}

float World::getProgress() const {
    if (level.waves.empty() or cleared){return 1.0f;}
    int time = level.waves.back().time;
    if (!time){return 1.0f;}
    else {
        return std::min(static_cast<float>(tick) / static_cast<float>(time), 1.0f);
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
    // the area: from the left edge of the leftmost column to the right edge of the rightmost column
    const float left  = -1.0f + static_cast<float>(center.column - radius) * CELL_WIDTH;
    const float right = -1.0f + static_cast<float>(center.column + radius + 1) * CELL_WIDTH;
    for (const std::unique_ptr<Zombie>& zombie : zombies) {
        const Rect hitbox = zombie -> getHitbox();
        if (!zombie -> isDead() and std::abs(zombie -> getLane() - center.row) <= radius
            and hitbox.right() > left and hitbox.left() < right) {   // the hitbox overlaps the area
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
