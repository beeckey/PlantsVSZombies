#include "logic/model/Zombie.h"
#include "logic/model/zombie_states/ZombieState.h"
#include "logic/model/zombie_states/WalkingState.h"
#include "logic/model/zombie_states/DyingState.h"
#include "logic/model/zombie_states/EatingState.h"

namespace logic {

Zombie::Zombie(ZombieType type, Vec2 position, float width, float height, int lane, const ZombieStats& stats) : EntityModel(position, width, height),
    speed(stats.speed), health(stats.health), armour(stats.armour),
    biteDamage(stats.biteDamage), lane(lane), biteInterval(stats.biteInterval), type(type),
    state(std::make_unique<WalkingState>())
    {
}

Zombie::~Zombie() = default;

void Zombie::update(WorldContext& context) {
    Event eventStateChanged = makeEvent(EventType::StateChanged);
    if (dead and state->getName() != "Dying") {
        state = std::make_unique<DyingState>();
        eventStateChanged.identifier = state -> getName();
        notifyObservers(eventStateChanged);
    }
    std::unique_ptr<ZombieState> next = state->update(*this, context);
    if (next) {
        state = std::move(next);
        eventStateChanged.identifier = state -> getName();
        notifyObservers(eventStateChanged);
    }
    if (dead and state->getName() != "Dying") {
        state = std::make_unique<DyingState>();
        eventStateChanged.identifier = state -> getName();
        notifyObservers(eventStateChanged);
    }

    if (slowTicksLeft) {
        slowTicksLeft -= 1;
        if (!slowTicksLeft){notifyObservers(makeEvent(EventType::SlowEnded));}
    }
}

void Zombie::move() {
    if (slowTicksLeft) {
        position.x -= (speed * slowFactor);
    }
    else {
        position.x -= speed;
    }
    notifyObservers(makeEvent(EventType::Moved));
}

void Zombie::move(float distance) { //only called when vaulting to avoid 'slow jump'
    position.x -= distance;
    notifyObservers(makeEvent(EventType::Moved));
}

void Zombie::takeDamage(int damage) {
    if (dead) {return;}

    if (armour == 0) {health -= damage;}
    else if (armour > damage){armour -= damage;}
    else if (armour == damage) {
        armour = 0; onArmourLost();
        // TODO: make eventArmourLost HERE (Event eventArmourLost = makeEvent(EventType::ArmourLost);), after the armour changed
        Event eventArmourLost = makeEvent(EventType::ArmourLost);
        eventArmourLost.value = health;
        notifyObservers(eventArmourLost);
    }
    else if (armour < damage) {
        damage -= armour;
        armour = 0;
        health -= damage;
        onArmourLost();
        // TODO: and HERE too (the same line), after the armour changed
        Event eventArmourLost = makeEvent(EventType::ArmourLost);
        eventArmourLost.value = health;
        notifyObservers(eventArmourLost);
    }
    // TODO: make eventDamaged HERE (Event eventDamaged = makeEvent(EventType::Damaged);), after the armour and health changed
    Event eventDamaged = makeEvent(EventType::Damaged);
    eventDamaged.value = health;
    notifyObservers(eventDamaged);
    if (health <= 0){kill(DeathCause::Plant);}
}

void Zombie::kill(DeathCause cause) {
    if (isDead()){return;}
    dead = true;
    Event event = makeEvent(EventType::Died);
    event.cause = cause;
    notifyObservers(event);
}

void Zombie::applySlow(float factor, int ticks) {
    slowTicksLeft = ticks;
    slowFactor = factor;
    notifyObservers(makeEvent(EventType::SlowStarted));
}

std::unique_ptr<ZombieState> Zombie::onReachPlant() {
    return std::make_unique<EatingState>();
}

int Zombie::getBiteInterval() const {
    if (slowTicksLeft) {
        return static_cast<int>(std::lround(biteInterval / slowFactor));
    }
    return biteInterval;
}

// TODO: also event.armour = armour (so a view can show a dented cone, a torn newspaper, ...)
Event Zombie::makeEvent(EventType eventType) const {
    Event event = EntityModel::makeEvent(eventType);
    event.lane = lane;
    event.armour = armour;
    event.identifier = zombieName(type);
    return event;
}

int Zombie::getBiteDamage() const {
    return biteDamage;
}

void Zombie::onArmourLost() {
}

ZombieType Zombie::getType() const {
    return type;
}

int Zombie::getLane() const {
    return lane;
}

std::string_view Zombie::getStateName() const {
    return state -> getName();
}
}// namespace logic
