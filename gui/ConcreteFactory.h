#ifndef PVZ_GUI_CONCRETEFACTORY_H
#define PVZ_GUI_CONCRETEFACTORY_H

#include "gui/TextureAtlas.h"
#include "logic/factory/AbstractFactory.h"
#include "logic/factory/ModelFactory.h"

#include <memory>

namespace gui {

// The factory of the graphical game (Abstract Factory): the World asks it for entities and gets the bare
// models of the ModelFactory, each with its view already attached as an observer. The World never knows
// that views exist. (In this step it only passes the models on; the views follow in the next step.)
class ConcreteFactory final : public logic::AbstractFactory {
public:
    ConcreteFactory(std::shared_ptr<const logic::Stats> stats, const TextureAtlas& atlas);

    [[nodiscard]] std::unique_ptr<logic::Plant> createPlant(logic::PlantType type, logic::Cell cell) override;
    [[nodiscard]] std::unique_ptr<logic::Zombie> createZombie(logic::ZombieType type, int lane) override;
    [[nodiscard]] std::unique_ptr<logic::Projectile> createProjectile(const logic::Shot& shot) override;
    [[nodiscard]] std::unique_ptr<logic::Sun> createSun(int id, logic::Vec2 position, float landingY) override;
    [[nodiscard]] std::unique_ptr<logic::LawnMower> createLawnMower(int lane) override;

private:
    logic::ModelFactory models;
    const TextureAtlas& atlas;
};

} // namespace gui

#endif // PVZ_GUI_CONCRETEFACTORY_H
