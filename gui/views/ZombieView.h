#ifndef PVZ_GUI_VIEWS_ZOMBIEVIEW_H
#define PVZ_GUI_VIEWS_ZOMBIEVIEW_H

#include "gui/views/EntityView.h"

#include <string>

namespace gui {

// A zombie: walks, eats, (Pole Vaulter) runs and jumps, and falls over when it dies. Which animation comes
// from the StateChanged events ("Walking", "Eating", "Vaulting", "Dying"). After the death animation the view
// is finished. (Damage, armour and slow visuals come later.)
class ZombieView final : public EntityView {
public:
    ZombieView(const TextureAtlas& atlas, logic::Vec2 position, int lane, logic::ZombieType type);

    // Also: a dying zombie is finished once its death animation is done.
    void animate(float dt) override;

protected:
    void onModelEvent(const logic::Event& event) override;
    // On the ground line of its row (80 px below the top of the row), the drawn body around the model's x.
    [[nodiscard]] sf::Vector2f anchor(const Camera& camera) const override;
    [[nodiscard]] int getLayer() const override;

private:
    // The animation for a state of this zombie type, e.g. "Eating" for a Conehead -> "zombie_cone/eat".
    [[nodiscard]] std::string clipFor(std::string_view state) const;

    logic::ZombieType type = logic::ZombieType::Basic;
    bool isDying = false;
    bool hasVaulted = false;
};

} // namespace gui

#endif // PVZ_GUI_VIEWS_ZOMBIEVIEW_H
