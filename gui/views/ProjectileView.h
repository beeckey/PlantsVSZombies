#ifndef PVZ_GUI_VIEWS_PROJECTILEVIEW_H
#define PVZ_GUI_VIEWS_PROJECTILEVIEW_H

#include "gui/views/EntityView.h"

#include <string_view>

namespace gui {

// A pea: normal, frozen or on fire. A Torchwood changes its kind (StateChanged with the new kind as identifier:
// "Normal", "Frozen", "Fire"); it is finished when it hits a zombie or leaves the lawn (Died).
class ProjectileView final : public EntityView {
public:
    ProjectileView(const TextureAtlas& atlas, logic::Vec2 position, int lane, logic::ProjectileType type);

protected:
    void onModelEvent(const logic::Event& event) override;
    [[nodiscard]] sf::Vector2f anchor(const Camera& camera) const override;
    [[nodiscard]] int getLayer() const override;

private:
    // The animation of a kind of pea: Normal "projectile/pea", Frozen "projectile/snowpea", Fire "projectile/firepea".
    [[nodiscard]] static std::string_view clipFor(logic::ProjectileType type);
};

} // namespace gui

#endif // PVZ_GUI_VIEWS_PROJECTILEVIEW_H
