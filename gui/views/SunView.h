#ifndef PVZ_GUI_VIEWS_SUNVIEW_H
#define PVZ_GUI_VIEWS_SUNVIEW_H

#include "gui/views/EntityView.h"

namespace gui {

// A sun: falls (Moved) and lies still, drawn over everything (its own row after the last lawn row). It is
// finished when it is collected or disappears (Died).
class SunView final : public EntityView {
public:
    SunView(const TextureAtlas& atlas, logic::Vec2 position);

protected:
    void onModelEvent(const logic::Event& event) override;
    [[nodiscard]] sf::Vector2f anchor(const Camera& camera) const override;
    [[nodiscard]] int getLayer() const override;
};

} // namespace gui

#endif // PVZ_GUI_VIEWS_SUNVIEW_H
