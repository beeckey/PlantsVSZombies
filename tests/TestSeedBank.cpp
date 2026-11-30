#include "logic/config/Stats.h"
#include "logic/core/Types.h"
#include "logic/errors/InvalidActionError.h"
#include "logic/errors/PvzError.h"
#include "logic/world/SeedBank.h"
#include "tests/TestHelpers.h"

#include <string>
#include <vector>

using logic::InvalidActionError;
using logic::PlantType;
using logic::SeedBank;
using logic::SeedPacket;
using tests::check;

namespace {

// Small, made-up stats so the numbers in the tests are easy to follow (no file needed).
logic::Stats makeStats() {
    logic::Stats stats;
    stats.plants[PlantType::Sunflower].cost = 50;
    stats.plants[PlantType::Sunflower].cooldown = 10;
    stats.plants[PlantType::Peashooter].cost = 100;
    stats.plants[PlantType::Peashooter].cooldown = 20;
    stats.plants[PlantType::WallNut].cost = 50;
    stats.plants[PlantType::WallNut].cooldown = 30;
    return stats;
}

// A level with Sunflower and Peashooter (not the Wall-nut), starting with 150 sun.
SeedBank makeBank(int startingSun = 150) {
    return SeedBank{{PlantType::Sunflower, PlantType::Peashooter}, makeStats(), startingSun};
}

// What buy() threw: nothing (empty), or the message of an InvalidActionError.
struct BuyResult {
    bool threw = false;
    bool invalidAction = false;
    std::string message;
};

BuyResult tryBuy(SeedBank& bank, PlantType type) {
    BuyResult result;
    try {
        bank.buy(type);
    } catch (const InvalidActionError& error) {
        result.threw = true;
        result.invalidAction = true;
        result.message = error.what();
    } catch (const std::exception& error) {
        result.threw = true;
        result.message = error.what();
    }
    return result;
}

// THE START OF A LEVEL =============================================================================

void testStart() {
    const SeedBank bank = makeBank();
    check(bank.getSun() == 150, "the starting sun");
    const std::vector<SeedPacket>& packets = bank.getPackets();
    check(packets.size() == 2, "one packet per available plant");
    if (packets.size() == 2) {
        check(packets[0].plantType == PlantType::Sunflower && packets[1].plantType == PlantType::Peashooter,
              "in the order of the level file");
        check(packets[1].cost == 100 && packets[1].cooldown == 20, "cost and cooldown from the stats");
        check(packets[0].ticksUntilReady == 0 && packets[1].ticksUntilReady == 0, "every packet starts ready");
    }
}

void testFindPacket() {
    const SeedBank bank = makeBank();
    const SeedPacket* peashooter = bank.findPacket(PlantType::Peashooter);
    check(peashooter != nullptr && peashooter->plantType == PlantType::Peashooter, "findPacket finds the Peashooter");
    check(peashooter == &bank.getPackets()[1], "the packet in the bank itself, not a copy");
    check(bank.findPacket(PlantType::WallNut) == nullptr, "a plant that isn't in the level: nullptr");
}

// BUYING ===========================================================================================

void testBuyPaysAndStartsCooldown() {
    SeedBank bank = makeBank();
    const BuyResult result = tryBuy(bank, PlantType::Peashooter);
    check(!result.threw, "a Peashooter with 150 sun can be bought (got: " + result.message + ")");
    check(bank.getSun() == 50, "it costs 100: 50 sun left");
    check(bank.findPacket(PlantType::Peashooter)->ticksUntilReady == 20, "its packet recharges for its cooldown");
    check(bank.findPacket(PlantType::Sunflower)->ticksUntilReady == 0, "the other packets stay ready");
}

void testExactlyEnoughSun() {
    SeedBank bank = makeBank(100);
    check(!tryBuy(bank, PlantType::Peashooter).threw, "exactly enough sun (100 for 100) is enough");
    check(bank.getSun() == 0, "0 sun left");
}

// INVALID ACTIONS (and nothing changes) ============================================================

void testNotAvailable() {
    SeedBank bank = makeBank();
    const BuyResult result = tryBuy(bank, PlantType::WallNut);
    check(result.invalidAction, "a plant that isn't in the level: InvalidActionError");
    check(result.message == "WallNut is not available in this level", "message: " + result.message);
    check(bank.getSun() == 150, "no sun was paid");
}

void testNotEnoughSun() {
    SeedBank bank = makeBank(99);
    const BuyResult result = tryBuy(bank, PlantType::Peashooter);
    check(result.invalidAction, "99 sun for a Peashooter of 100: InvalidActionError");
    check(result.message == "not enough sun for Peashooter", "the message of the assignment: " + result.message);
    check(bank.getSun() == 99, "no sun was paid");
    check(bank.findPacket(PlantType::Peashooter)->ticksUntilReady == 0, "and the cooldown didn't start");
}

void testRecharging() {
    SeedBank bank = makeBank(500);
    (void)tryBuy(bank, PlantType::Sunflower);
    const BuyResult result = tryBuy(bank, PlantType::Sunflower);
    check(result.invalidAction, "buying the same plant again at once: InvalidActionError");
    check(result.message == "Sunflower is still recharging", "message: " + result.message);
    check(bank.getSun() == 450, "only the first one was paid");
    check(bank.findPacket(PlantType::Sunflower)->ticksUntilReady == 10, "the cooldown didn't restart");
}

// Recharging comes before 'not enough sun': a recharging packet says so, even without sun.
void testRechargingBeforeSun() {
    SeedBank bank = makeBank(50);
    (void)tryBuy(bank, PlantType::Sunflower); // 0 sun left
    check(tryBuy(bank, PlantType::Sunflower).message == "Sunflower is still recharging",
          "recharging and no sun: the packet is checked first");
}

// It is a PvzError too, so the GUI can catch every error of the game at once.
void testIsPvzError() {
    SeedBank bank = makeBank();
    bool caught = false;
    try {
        bank.buy(PlantType::WallNut);
    } catch (const logic::PvzError&) {
        caught = true;
    }
    check(caught, "an InvalidActionError can be caught as a PvzError");
}

// SUN AND COOLDOWN =================================================================================

void testAddSun() {
    SeedBank bank = makeBank(0);
    bank.addSun(25);
    bank.addSun(25);
    check(bank.getSun() == 50, "two suns of 25: 50");
    check(!tryBuy(bank, PlantType::Sunflower).threw, "and now a Sunflower can be bought");
}

void testCooldownCountsDown() {
    SeedBank bank = makeBank(500);
    (void)tryBuy(bank, PlantType::Sunflower); // cooldown 10
    for (int i = 0; i < 9; ++i) {
        bank.update();
    }
    check(bank.findPacket(PlantType::Sunflower)->ticksUntilReady == 1, "after 9 ticks: 1 tick left");
    check(tryBuy(bank, PlantType::Sunflower).message == "Sunflower is still recharging", "so still recharging");
    bank.update();
    check(bank.findPacket(PlantType::Sunflower)->ticksUntilReady == 0, "after 10 ticks: ready");
    check(!tryBuy(bank, PlantType::Sunflower).threw, "and it can be bought again");
}

void testCooldownStopsAtZero() {
    SeedBank bank = makeBank();
    for (int i = 0; i < 5; ++i) {
        bank.update();
    }
    check(bank.findPacket(PlantType::Sunflower)->ticksUntilReady == 0, "a ready packet stays at 0 (never negative)");
}

// An empty level: no packets, everything is "not available".
void testNoPlants() {
    SeedBank bank{{}, makeStats(), 100};
    check(bank.getPackets().empty(), "no plants: no packets");
    check(tryBuy(bank, PlantType::Sunflower).invalidAction, "and nothing can be bought");
}

} // namespace

int main() {
    testStart();
    testFindPacket();
    testBuyPaysAndStartsCooldown();
    testExactlyEnoughSun();
    testNotAvailable();
    testNotEnoughSun();
    testRecharging();
    testRechargingBeforeSun();
    testIsPvzError();
    testAddSun();
    testCooldownCountsDown();
    testCooldownStopsAtZero();
    testNoPlants();
    return tests::result();
}
