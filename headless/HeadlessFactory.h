#ifndef PVZ_HEADLESS_HEADLESSFACTORY_H
#define PVZ_HEADLESS_HEADLESSFACTORY_H

#include "logic/factory/AbstractFactory.h"
#include "logic/factory/ModelFactory.h"

namespace headless {

// The factory without graphics: the bare models, no views. Used by the headless executable and the tests.
class HeadlessFactory final : public logic::AbstractFactory {
public:
    explicit HeadlessFactory(std::shared_ptr<const logic::Stats> stats);

    [[nodiscard]] std::unique_ptr<logic::Plant> createPlant(logic::PlantType type, logic::Cell cell) override;
    [[nodiscard]] std::unique_ptr<logic::Zombie> createZombie(logic::ZombieType type, int lane) override;
    [[nodiscard]] std::unique_ptr<logic::Projectile> createProjectile(const logic::Shot& shot) override;
    [[nodiscard]] std::unique_ptr<logic::Sun> createSun(int id, logic::Vec2 position, float landingY) override;
    [[nodiscard]] std::unique_ptr<logic::LawnMower> createLawnMower(int lane) override;

private:
    logic::ModelFactory models;
};

} // namespace headless

#endif // PVZ_HEADLESS_HEADLESSFACTORY_H
