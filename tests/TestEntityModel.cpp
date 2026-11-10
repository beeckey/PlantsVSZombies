#include "logic/core/Types.h"
#include "logic/model/EntityModel.h"
#include "tests/TestHelpers.h"

using logic::EntityModel;
using logic::Rect;
using logic::Vec2;
using tests::almostEqual;
using tests::check;

namespace {

// EntityModel is abstract, so the tests need a minimal subclass.
class TestEntity : public EntityModel {
public:
    TestEntity(Vec2 position, float width, float height) : EntityModel(position, width, height) {}

    void update(logic::WorldContext& /*context*/) override {}
};

void testPosition() {
    const TestEntity entity(Vec2{0.5f, 0.2f}, 0.1f, 0.3f);
    check(almostEqual(entity.getPosition().x, 0.5f), "EntityModel position x");
    check(almostEqual(entity.getPosition().y, 0.2f), "EntityModel position y");
}

void testStartsAlive() {
    const TestEntity entity(Vec2{0.5f, 0.2f}, 0.1f, 0.3f);
    check(!entity.isDead(), "EntityModel starts alive");
}

// The position is the centre, so the hitbox starts half the size to the left and above it.
void testHitbox() {
    const TestEntity entity(Vec2{0.5f, 0.2f}, 0.1f, 0.3f);
    const Rect hitbox = entity.getHitbox();
    check(almostEqual(hitbox.left(), 0.45f), "EntityModel hitbox left");
    check(almostEqual(hitbox.top(), 0.05f), "EntityModel hitbox top");
    check(almostEqual(hitbox.right(), 0.55f), "EntityModel hitbox right");
    check(almostEqual(hitbox.bottom(), 0.35f), "EntityModel hitbox bottom");
}

} // namespace

int main() {
    testPosition();
    testStartsAlive();
    testHitbox();
    return tests::result();
}
