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
// - the Wall-nut cracks: "idle_cracked1" at 2/3 of its health, "idle_cracked2" at 1/3 (the health left comes with Damaged);
// - Cherry Bomb and Potato Mine show an explosion image for a moment when they explode (Exploded).
// It is finished when the plant dies (eaten or shoveled), or after its explosion.
class PlantView final : public EntityView {
public:
    // maxHealth: its health when it is planted (from the stats), to know how cracked a Wall-nut is.
    PlantView(const TextureAtlas& atlas, logic::Vec2 position, logic::Cell cell, logic::PlantType type, int maxHealth);

    // Also: after one "shoot" back to "idle", after "arming" to "armed", and finished when the explosion is over.
    void animate(float dt) override;

protected:
    void onModelEvent(const logic::Event& event) override;
    // The top-left corner of its cell (the sprite pack anchors plants there). While exploding: the explosion
    // image (200 x 200, its origin is its top-left corner) centred on the middle of the cell.
    [[nodiscard]] sf::Vector2f anchor(const Camera& camera) const override;
    [[nodiscard]] int getLayer() const override;

private:
    // "peashooter/shoot": the folder is the plant's name in lower case, then the animation.
    [[nodiscard]] std::string clip(std::string_view animationName) const;
    // "idle", or for a cracked Wall-nut "idle_cracked1" / "idle_cracked2".
    [[nodiscard]] std::string idleName() const;

    // How long an explosion image stays (seconds).
    static constexpr float EXPLOSION_SECONDS = 0.6f;
    logic::PlantType type = logic::PlantType::Sunflower;
    bool shooting = false;
    bool arming = false;
    int maxHealth = 0;
    int healthLeft = 0;
    bool exploding = false;
    float explosionTimeLeft = 0.0f;

};

} // namespace gui

#endif // PVZ_GUI_VIEWS_PLANTVIEW_H
