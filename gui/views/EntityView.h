#ifndef PVZ_GUI_VIEWS_ENTITYVIEW_H
#define PVZ_GUI_VIEWS_ENTITYVIEW_H

#include "gui/Animation.h"
#include "gui/Camera.h"
#include "gui/TextureAtlas.h"
#include "logic/core/Event.h"
#include "logic/core/Observer.h"
#include "logic/core/Types.h"

#include <SFML/Graphics/RenderWindow.hpp>

#include <string_view>
#include <utility>

namespace gui {

// What one entity looks like (the View of MVC). It is an Observer of its model: the ConcreteFactory attaches
// it when the model is made, and from then on it only knows the model through its events. It keeps its own
// copy of the position (from Moved) and plays the right animation for what the events say.
// The LevelState owns the views (a shared_ptr: the model only has a weak_ptr), lets them animate, draws them
// in draw order and removes a view once it is finished (e.g. after the death animation).
class EntityView : public logic::Observer {
public:
    // position: where the model is when it is made (a model doesn't send Moved before it moves).
    // row: its lane, for the draw order.
    EntityView(const TextureAtlas& atlas, logic::Vec2 position, int row);

    // Template Method: what every view does with an event (Moved -> the new position, Damaged -> a white flash,
    // SlowStarted / SlowEnded -> blue or not), then onModelEvent, where each kind of view reacts in its own way.
    void onEvent(const logic::Event& event) override;
    // dt: the real seconds since the last frame. Virtual: a view may check here whether a one-off animation
    // (death, ...) has finished.
    virtual void animate(float dt);
    // The current frame of the animation, with the clip's origin on anchor(camera); tinted blue while slowed, and
    // drawn a second time on top with additive blending (so: brighter, whiter) while it flashes.
    void draw(sf::RenderWindow& window, const Camera& camera) const;

    // Drawn row by row (top row first), and within a row by layer: mower 0, plant 1, zombie 2, projectile 3.
    [[nodiscard]] std::pair<int, int> getDrawOrder() const;
    // True when the view can be removed (its model is gone and nothing is left to show).
    [[nodiscard]] bool isFinished() const;

protected:
    // What this kind of view does with an event (another state -> another animation, ...).
    virtual void onModelEvent(const logic::Event& event) = 0;
    // The pixel where the origin of the clip must go (each kind of entity stands differently in its cell).
    [[nodiscard]] virtual sf::Vector2f anchor(const Camera& camera) const = 0;
    [[nodiscard]] virtual int getLayer() const = 0;

    // Starts the animation with this name ("zombie_basic/walk").
    void play(std::string_view clipName);
    // Marks the view as finished: the LevelState removes it.
    void finish();

    const TextureAtlas& atlas;
    Animation animation;
    logic::Vec2 position;
    int row = 0;

private:
    // How long a hit makes the view flash white (seconds).
    static constexpr float FLASH_SECONDS = 0.1f;

    bool finished = false;
    float flashTimeLeft = 0.0f;
    bool slowed = false;
};

} // namespace gui

#endif // PVZ_GUI_VIEWS_ENTITYVIEW_H
