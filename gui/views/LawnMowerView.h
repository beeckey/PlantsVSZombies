#ifndef PVZ_GUI_VIEWS_LAWNMOWERVIEW_H
#define PVZ_GUI_VIEWS_LAWNMOWERVIEW_H

#include "gui/views/EntityView.h"

namespace gui {

// A lawn mower: waits left of the lawn with its idle animation, follows the model when it drives (Moved)
// and is finished when the model is gone (Died, it left the lawn).
class LawnMowerView final : public EntityView {
public:
    LawnMowerView(const TextureAtlas& atlas, logic::Vec2 position, int lane);

protected:
    void onModelEvent(const logic::Event& event) override;
    [[nodiscard]] sf::Vector2f anchor(const Camera& camera) const override;
    [[nodiscard]] int getLayer() const override;
};

} // namespace gui

#endif // PVZ_GUI_VIEWS_LAWNMOWERVIEW_H
