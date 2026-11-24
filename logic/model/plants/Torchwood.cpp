#include "logic/model/plants/Torchwood.h"
#include "logic/model/Projectile.h"

namespace logic {


Torchwood::Torchwood(Vec2 position, float width, float height, Cell cell, const PlantStats& stats)
    : Plant(PlantType::Torchwood, position, width, height, cell, stats), damageMultiplier(stats.damageMultiplier) {
}

void Torchwood::update(WorldContext& context) {
    //same as wallnut, doesn't do anything really
}

void Torchwood::onPeaPass(Projectile& projectile) {
    switch (projectile.getType()) {
        case ProjectileType::Frozen:
            projectile.thaw();
            break;
        case ProjectileType::Normal:
            projectile.ignite(damageMultiplier);
            break;
        case ProjectileType::Fire:
            break;
    }
}

} // namespace logic
