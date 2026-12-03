#ifndef PVZ_GUI_CONCRETEFACTORY_H
#define PVZ_GUI_CONCRETEFACTORY_H

#include "gui/TextureAtlas.h"
#include "gui/views/EntityView.h"
#include "logic/factory/AbstractFactory.h"
#include "logic/factory/ModelFactory.h"

#include <functional>
#include <memory>

namespace gui {

// The factory of the graphical game (Abstract Factory): the World asks it for entities and gets the bare
// models of the ModelFactory, each with its view already attached as an observer. The World never knows
// that views exist. Every new view is handed to the LevelState (onViewCreated), which owns and draws it.
// (Only zombies have a view so far; the other views follow.)
class ConcreteFactory final : public logic::AbstractFactory {
public:
    // Called with every new view, so the LevelState can keep it.
    using ViewCallback = std::function<void(std::shared_ptr<EntityView>)>;

    ConcreteFactory(std::shared_ptr<const logic::Stats> stats, const TextureAtlas& atlas, ViewCallback onViewCreated);

    [[nodiscard]] std::unique_ptr<logic::Plant> createPlant(logic::PlantType type, logic::Cell cell) override;
    [[nodiscard]] std::unique_ptr<logic::Zombie> createZombie(logic::ZombieType type, int lane) override;
    [[nodiscard]] std::unique_ptr<logic::Projectile> createProjectile(const logic::Shot& shot) override;
    [[nodiscard]] std::unique_ptr<logic::Sun> createSun(int id, logic::Vec2 position, float landingY) override;
    [[nodiscard]] std::unique_ptr<logic::LawnMower> createLawnMower(int lane) override;

private:
    // TODO: member, BEFORE models: the stats (std::shared_ptr<const logic::Stats>): the views need the max armour (and later the max health)
    std::shared_ptr<const logic::Stats> stats;
    logic::ModelFactory models;
    const TextureAtlas& atlas;
    ViewCallback onViewCreated;
};

} // namespace gui

#endif // PVZ_GUI_CONCRETEFACTORY_H
