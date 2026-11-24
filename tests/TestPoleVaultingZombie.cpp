#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/model/Plant.h"
#include "logic/model/plants/PotatoMine.h"
#include "logic/model/zombies/PoleVaultingZombie.h"
#include "logic/model/zombie_states/VaultingState.h"
#include "tests/FakeWorldContext.h"
#include "tests/TestHelpers.h"

using logic::Cell;
using logic::DeathCause;
using logic::Plant;
using logic::PoleVaultingZombie;
using logic::Vec2;
using logic::VaultingState;
using logic::ZombieStats;
using tests::almostEqual;
using tests::check;

namespace {

// Simple numbers: 0.02 per tick with the pole, 0.01 after the vault, a bite every 30 ticks.
ZombieStats makeStats() {
    ZombieStats stats;
    stats.health = 500;
    stats.speed = 0.02f;
    stats.walkSpeed = 0.01f;
    stats.biteDamage = 50;
    stats.biteInterval = 30;
    stats.reward = 250;
    return stats;
}

// Centre x 0.5, width 0.1: hitbox from 0.45 to 0.55.
PoleVaultingZombie makeZombie() {
    return PoleVaultingZombie(Vec2{0.5f, 0.2f}, 0.1f, 0.3f, 1, makeStats());
}

// Plant is abstract, so the tests need a small subclass.
// Centre x 0.4, width 0.2: hitbox from 0.3 to 0.5, so it overlaps the zombie.
class TestPlant : public Plant {
public:
    explicit TestPlant(int health) : Plant(logic::PlantType::WallNut, Vec2{0.4f, 0.2f}, 0.2f, 0.3f, Cell{1, 6}, makePlantStats(health)) {}

    void update(logic::WorldContext& /*context*/) override {}

private:
    static logic::PlantStats makePlantStats(int health) {
        logic::PlantStats stats;
        stats.health = health;
        return stats;
    }
};

// Runs the vault from the start: update 1 touches the plant, update 2 is the first tick
// in the air (the plant must still be there to compute the landing). Then the plant is
// removed from the context, because FakeWorldContext doesn't look at positions.
// After this, VAULT_TICKS - 1 ticks of the vault are left.
void startVault(PoleVaultingZombie& zombie, tests::FakeWorldContext& context) {
    zombie.update(context);
    zombie.update(context);
    context.plant = nullptr;
}

// Without a plant in front of it, it runs at speed (with pole).
void testRunsWithPole() {
    tests::FakeWorldContext context;
    PoleVaultingZombie zombie = makeZombie();
    check(zombie.hasPole(), "starts with a pole");
    check(zombie.getStateName() == "Walking", "starts Walking");

    for (int tick = 0; tick < 10; ++tick) {
        zombie.update(context);
    }
    check(almostEqual(zombie.getPosition().x, 0.5f - 10 * 0.02f), "runs at speed with the pole");
    check(zombie.hasPole(), "still has the pole");
}

// Reaching a plant: state "Vaulting", the pole is gone at once, the plant takes no damage.
void testStartsVaulting() {
    tests::FakeWorldContext context;
    TestPlant plant(50); // one bite would kill it
    context.plant = &plant;
    PoleVaultingZombie zombie = makeZombie();

    zombie.update(context);
    check(zombie.getStateName() == "Vaulting", "Vaulting after touching a plant");
    check(!zombie.hasPole(), "pole is lost when the vault starts");

    // Far longer than one bite interval: if it were eating, the plant would be dead.
    for (int tick = 0; tick < 40; ++tick) {
        zombie.update(context);
    }
    check(zombie.getStateName() == "Vaulting", "still Vaulting");
    check(!plant.isDead(), "the plant isn't eaten");
}

// After exactly VAULT_TICKS ticks in the air: "Walking", past the plant, at walkSpeed.
void testLandsAfterVault() {
    tests::FakeWorldContext context;
    TestPlant plant(100);
    context.plant = &plant;
    PoleVaultingZombie zombie = makeZombie();

    startVault(zombie, context);
    check(zombie.getPosition().x < 0.5f, "moves during the vault");
    for (int tick = 0; tick < VaultingState::VAULT_TICKS - 2; ++tick) {
        zombie.update(context);
    }
    check(zombie.getStateName() == "Vaulting", "still Vaulting one tick before the end");

    zombie.update(context);
    check(zombie.getStateName() == "Walking", "Walking after VAULT_TICKS ticks");
    check(zombie.getHitbox().right() < plant.getHitbox().left(), "lands left of the plant");
    check(!zombie.getHitbox().intersects(plant.getHitbox()), "no longer touches the plant");
    check(almostEqual(zombie.getPosition().x, 0.25f, 0.001f), "lands just past the plant (0.3 - 0.05)");

    const float landedX = zombie.getPosition().x;
    for (int tick = 0; tick < 10; ++tick) {
        zombie.update(context);
    }
    check(almostEqual(zombie.getPosition().x, landedX - 10 * 0.01f), "walks at walkSpeed after the vault");
}

// Slowed during the vault: still exactly VAULT_TICKS ticks, and it lands at the same spot.
void testSlowDoesNotExtendVault() {
    tests::FakeWorldContext context;
    TestPlant plant(100);
    context.plant = &plant;
    PoleVaultingZombie zombie = makeZombie();

    zombie.update(context);           // touches the plant
    zombie.applySlow(0.5f, 1000);     // slowed while in the air
    zombie.update(context);           // first tick in the air
    context.plant = nullptr;
    for (int tick = 0; tick < VaultingState::VAULT_TICKS - 2; ++tick) {
        zombie.update(context);
    }
    check(zombie.getStateName() == "Vaulting", "slowed: still Vaulting one tick before the end");

    zombie.update(context);
    check(zombie.getStateName() == "Walking", "slowed: Walking after exactly VAULT_TICKS ticks");
    check(almostEqual(zombie.getPosition().x, 0.25f, 0.001f), "slowed: lands at the same spot");

    // The slow still counts for walking afterwards.
    const float landedX = zombie.getPosition().x;
    for (int tick = 0; tick < 10; ++tick) {
        zombie.update(context);
    }
    check(almostEqual(zombie.getPosition().x, landedX - 10 * 0.01f * 0.5f), "walkSpeed times the slow after landing");
}

// Without a pole, the next plant gets eaten instead of vaulted.
void testEatsSecondPlant() {
    tests::FakeWorldContext context;
    TestPlant firstPlant(100);
    TestPlant secondPlant(50); // one bite kills it
    context.plant = &firstPlant;
    PoleVaultingZombie zombie = makeZombie();

    startVault(zombie, context);
    for (int tick = 0; tick < VaultingState::VAULT_TICKS - 1; ++tick) {
        zombie.update(context);
    }
    check(zombie.getStateName() == "Walking", "landed");

    context.plant = &secondPlant;
    zombie.update(context);
    check(zombie.getStateName() == "Eating", "eats the second plant");

    for (int tick = 0; tick < 30; ++tick) {
        zombie.update(context);
    }
    check(secondPlant.isDead(), "the second plant is eaten");
    check(!firstPlant.isDead(), "the first plant was never bitten");
}

// The plant dies during the vault: the vault still finishes.
void testPlantDiesDuringVault() {
    tests::FakeWorldContext context;
    TestPlant plant(100);
    context.plant = &plant;
    PoleVaultingZombie zombie = makeZombie();

    zombie.update(context); // touches the plant
    zombie.update(context); // first tick in the air
    plant.takeDamage(100);  // e.g. eaten by another zombie
    check(plant.isDead(), "the plant is dead");

    for (int tick = 0; tick < VaultingState::VAULT_TICKS - 2; ++tick) {
        zombie.update(context);
    }
    check(zombie.getStateName() == "Vaulting", "keeps vaulting over a dead plant");
    zombie.update(context);
    check(zombie.getStateName() == "Walking", "the vault still finishes");
    check(almostEqual(zombie.getPosition().x, 0.25f, 0.001f), "lands at the computed spot");
}

// The plant is gone before the first tick in the air: no vault, Walking again, pole lost.
void testPlantGoneBeforeVault() {
    tests::FakeWorldContext context;
    TestPlant plant(100);
    context.plant = &plant;
    PoleVaultingZombie zombie = makeZombie();

    zombie.update(context); // touches the plant
    context.plant = nullptr;
    zombie.update(context); // first tick in the air: nothing to vault over
    check(zombie.getStateName() == "Walking", "Walking again without a plant");
    check(!zombie.hasPole(), "the pole stays lost");
    check(almostEqual(zombie.getPosition().x, 0.5f), "didn't move during the cancelled vault");

    zombie.update(context);
    check(almostEqual(zombie.getPosition().x, 0.5f - 0.01f), "walks at walkSpeed");
}

// Killed during the vault: "Dying".
void testKilledDuringVault() {
    tests::FakeWorldContext context;
    TestPlant plant(100);
    context.plant = &plant;
    PoleVaultingZombie zombie = makeZombie();

    startVault(zombie, context);
    zombie.kill(DeathCause::Explosion);
    check(zombie.isDead(), "dead");

    const float x = zombie.getPosition().x;
    zombie.update(context);
    check(zombie.getStateName() == "Dying", "Dying when killed in the air");
    check(almostEqual(zombie.getPosition().x, x), "doesn't keep flying when dead");
}

// A Potato Mine at the same spot as TestPlant, armed after armTime ticks.
logic::PotatoMine makeMine(int armTime) {
    logic::PlantStats stats;
    stats.health = 300;
    stats.armTime = armTime;
    return logic::PotatoMine(Vec2{0.4f, 0.2f}, 0.2f, 0.3f, Cell{1, 6}, stats);
}

// The chosen rule: it vaults over an armed Potato Mine, and the mine doesn't explode.
void testVaultsOverArmedMine() {
    tests::FakeWorldContext context;
    logic::PotatoMine mine = makeMine(0);
    context.plant = &mine;
    PoleVaultingZombie zombie = makeZombie();

    startVault(zombie, context);
    check(zombie.getStateName() == "Vaulting", "vaults over the armed mine");
    for (int tick = 0; tick < VaultingState::VAULT_TICKS - 1; ++tick) {
        zombie.update(context);
    }
    check(zombie.getStateName() == "Walking", "landed past the mine");
    check(context.explosionCount == 0, "the mine didn't explode");
    check(!mine.isDead(), "the mine is still there");
    check(mine.isArmed(), "and still armed for the next zombie");
    check(!zombie.getHitbox().intersects(mine.getHitbox()), "lands past the mine");
}

// Without a pole it is a normal zombie: an armed mine explodes when it starts eating it.
void testArmedMineAfterVaultExplodes() {
    tests::FakeWorldContext context;
    TestPlant firstPlant(100);
    logic::PotatoMine mine = makeMine(0);
    context.plant = &firstPlant;
    PoleVaultingZombie zombie = makeZombie();

    startVault(zombie, context);
    for (int tick = 0; tick < VaultingState::VAULT_TICKS - 1; ++tick) {
        zombie.update(context);
    }
    context.plant = &mine;
    zombie.update(context); // Walking -> Eating
    zombie.update(context); // contact
    check(context.explosionCount == 1, "the mine explodes for a vaulter without a pole");
    check(mine.isDead(), "the mine is gone");
}

// The subclass passes its own type: no one has to tell it what it is.
void testType() {
    check(makeZombie().getType() == logic::ZombieType::PoleVaulting, "a PoleVaulting zombie knows its type");
}

} // namespace

int main() {
    testType();
    testRunsWithPole();
    testStartsVaulting();
    testLandsAfterVault();
    testSlowDoesNotExtendVault();
    testEatsSecondPlant();
    testPlantDiesDuringVault();
    testPlantGoneBeforeVault();
    testKilledDuringVault();
    testVaultsOverArmedMine();
    testArmedMineAfterVaultExplodes();
    return tests::result();
}
