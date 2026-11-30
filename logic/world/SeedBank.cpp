#include "logic/world/SeedBank.h"
#include "logic/errors/InvalidActionError.h"
#include <string>

namespace logic {

SeedBank::SeedBank(const std::vector<PlantType>& availablePlants, const Stats& stats, int startingSun)
    : sun{startingSun} {
    for (PlantType type : availablePlants) {
        SeedPacket packet;
        packet.plantType = type;
        packet.cost = stats.plants.at(type).cost;
        packet.cooldown = stats.plants.at(type).cooldown;
        packets.push_back(packet);
    }
}

void SeedBank::buy(PlantType type) {
    const std::string name{plantName(type)};
    SeedPacket* packet = nullptr;
    for (SeedPacket& candidate : packets) {
        if (candidate.plantType == type) {
            packet = &candidate;
        }
    }
    if (packet == nullptr){throw InvalidActionError{name + " is not available in this level"}; }
    else if (packet -> ticksUntilReady > 0){throw InvalidActionError{name + " is still recharging"};}
    else if (sun < packet -> cost){throw InvalidActionError{"not enough sun for " + name};}
    else {
        sun -= packet -> cost;
        packet -> ticksUntilReady = packet -> cooldown;
    }
}

void SeedBank::addSun(int amount) {
    sun += amount;
}

void SeedBank::update() {
    for (SeedPacket& packet : packets) {
        if (packet.ticksUntilReady > 0) { packet.ticksUntilReady--; }
    }
}

int SeedBank::getSun() const {
    return sun;
}

const std::vector<SeedPacket>& SeedBank::getPackets() const {
    return packets;
}

const SeedPacket* SeedBank::findPacket(PlantType type) const {
    for (const SeedPacket& packet : packets) {
        if (packet.plantType == type) {
            return &packet;
        }
    }
    return nullptr;
}

} // namespace logic
