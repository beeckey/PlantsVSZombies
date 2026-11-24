#include "logic/model/Projectile.h"
#include "logic/model/Zombie.h"
#include "logic/world/WorldContext.h"
#include "logic/model/Plant.h"

namespace logic {

Projectile::Projectile(Vec2 position, float width, float height, const Shot& shot, const ProjectileStats& stats)
    : EntityModel(position, width, height), damage(shot.damage), lane(shot.lane), type(shot.type),
    slowFactor(shot.slowFactor),slowDuration(shot.slowDuration), speed(stats.speed){
}

void Projectile::update(WorldContext& context) {
    if (isDead()){return;}
    position.x += speed; //+ is to the right
    if (getHitbox().left() > 1.0f) {
        dead = true;
        return;
    }
    Plant* plant = context.plantPassedBy(*this);
    if (plant and plant -> getCell().column != lastPassedColumn) {
        plant -> onPeaPass(*this);
        lastPassedColumn = plant -> getCell().column;
    }

    Zombie* zombie = context.zombieHitBy(*this);
    if (zombie) {
        zombie -> takeDamage(damage);
        if (type == ProjectileType::Frozen) {
            zombie -> applySlow(slowFactor, slowDuration);
        }
        dead = true;
    }
}

int Projectile::getLane() const {
    return lane;
}

int Projectile::getDamage() const {
    return damage;
}

ProjectileType Projectile::getType() const {
    return type;
}

void Projectile::thaw() {
    type = ProjectileType::Normal;
    slowFactor = 1.0;
    slowDuration = 0;
}

void Projectile::ignite(float multiplier) {
    type = ProjectileType::Fire;
    damage = static_cast<int>(std::lround(damage * multiplier));
}

} // namespace logic
