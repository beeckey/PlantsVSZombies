#ifndef PVZ_GUI_VIEWS_PLANTVIEW_H
#define PVZ_GUI_VIEWS_PLANTVIEW_H

#include "gui/views/EntityView.h"

#include <string>
#include <string_view>

namespace gui {

// A plant, standing in its cell. Every plant has its idle animation; on top of that:
// - Peashooter and SnowPea play "shoot" once for every pea (Shot), then idle again;
// - the Potato Mine is "unarmed" until it is armed (StateChanged "Armed"), then plays "arming" once and stays "armed";
// - the Cherry Bomb plays its "fuse" from the start, until it explodes.
// It is finished when the plant dies (eaten, exploded or shoveled). (Cracks and flashes come later.)
class PlantView final : public EntityView {
public:
    PlantView(const TextureAtlas& atlas, logic::Vec2 position, logic::Cell cell, logic::PlantType type);

    // Also: after one "shoot" back to "idle", after "arming" to "armed".
    void animate(float dt) override;

protected:
    void onModelEvent(const logic::Event& event) override;
    // The top-left corner of its cell (the sprite pack anchors plants there).
    [[nodiscard]] sf::Vector2f anchor(const Camera& camera) const override;
    [[nodiscard]] int getLayer() const override;

private:
    // "peashooter/shoot": the folder is the plant's name in lower case, then the animation.
    [[nodiscard]] std::string clip(std::string_view animationName) const;
    logic::PlantType type = logic::PlantType::Sunflower;
    bool shooting = false;
    bool arming = false;

};

} // namespace gui

#endif // PVZ_GUI_VIEWS_PLANTVIEW_H
