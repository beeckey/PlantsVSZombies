#ifndef PVZ_GUI_VIEWS_ZOMBIEVIEW_H
#define PVZ_GUI_VIEWS_ZOMBIEVIEW_H

#include "gui/views/EntityView.h"

#include <string>

namespace gui {

// A zombie: walks, eats, (Pole Vaulter) runs and jumps, and falls over when it dies. Which animation comes
// from the StateChanged events ("Walking", "Eating", "Vaulting", "Dying"). After the death animation the view
// is finished. Its armour is visible: a cone, bucket or newspaper gets dented / torn at 2/3 and 1/3 of its
// armour (the "_damaged1" / "_damaged2" animations); when it is gone, a cone or bucket zombie looks like a
// Basic one, and a Newspaper zombie gasps once and then walks and eats angrily.
class ZombieView final : public EntityView {
public:
    // maxArmour: its armour when it is made (from the stats), to know how dented it is.
    ZombieView(const TextureAtlas& atlas, logic::Vec2 position, int lane, logic::ZombieType type, int maxArmour);

    // Also: a dying zombie is finished once its death animation is done; after the gasp, walk angrily.
    void animate(float dt) override;

protected:
    void onModelEvent(const logic::Event& event) override;
    // On the ground line of its row (80 px below the top of the row), the drawn body around the model's x.
    // While vaulting: where the vault started. The "jump" animation moves the zombie 150 px left inside its
    // own frames, so the view must not move it as well (the model moves during the vault).
    [[nodiscard]] sf::Vector2f anchor(const Camera& camera) const override;
    [[nodiscard]] int getLayer() const override;

private:
    // The animation for a state of this zombie type, e.g. "Eating" for a Conehead -> "zombie_cone/eat".
    [[nodiscard]] std::string clipFor(std::string_view state) const;
    // 0 = whole, 1 = dented (armour <= 2/3), 2 = badly dented (armour <= 1/3). Always 0 without armour.
    [[nodiscard]] int damageStage() const;

    logic::ZombieType type = logic::ZombieType::Basic;
    bool isDying = false;
    bool hasVaulted = false;
    int maxArmour = 0;
    int armourLeft = 0;
    bool armourLost = false;
    bool gasping = false;
    std::string state = "Walking";
    float vaultStartX = 0.0f;
};

} // namespace gui

#endif // PVZ_GUI_VIEWS_ZOMBIEVIEW_H
