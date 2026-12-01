#include "gui/views/EntityView.h"

#include <SFML/Graphics/Sprite.hpp>

namespace gui {

EntityView::EntityView(const TextureAtlas& atlas, logic::Vec2 position, int row) : atlas{atlas}, position{position}, row{row} {
}

void EntityView::onEvent(const logic::Event& event) {
    if (event.type == logic::EventType::Moved) {
        position = logic::Vec2{event.x, event.y};
    }
    onModelEvent(event);
}

void EntityView::animate(float dt) {
    animation.advance(dt);
}

void EntityView::draw(sf::RenderWindow& window, const Camera& camera) const {
    if (animation.getClip() == nullptr) {return;}
    const Frame& frame = animation.currentFrame();
    sf::Sprite sprite{atlas.getPage(frame.page), frame.rect};    //this piece of the atlas
    sprite.setOrigin(animation.getClip() -> origin);                    //anchor point inside frame
    sprite.setPosition(anchor(camera));                                 //goes on this pixel
    window.draw(sprite);
}

std::pair<int, int> EntityView::getDrawOrder() const {
    return {row, getLayer()};
}

bool EntityView::isFinished() const {
    return finished;
}

void EntityView::play(std::string_view clipName) {
    animation.play(atlas.getClip(clipName));
}

void EntityView::finish() {
    finished = true;
}

} // namespace gui
