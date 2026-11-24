#include "logic/model/zombies/NewspaperZombie.h"

namespace logic {

//       itself doesn't get a type parameter: a Newspaper zombie always is one)

NewspaperZombie::NewspaperZombie(Vec2 position, float width, float height, int lane, const ZombieStats& stats)
    : Zombie(ZombieType::Newspaper, position, width, height, lane, stats),
      angrySpeed(stats.angrySpeed), angryBiteInterval(stats.angryBiteInterval) {
}

bool NewspaperZombie::isAngry() const {
    return angry;
}

void NewspaperZombie::onArmourLost() {
    speed = angrySpeed;
    biteInterval = angryBiteInterval;
    angry = true;
}

} // namespace logic
