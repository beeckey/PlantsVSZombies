#include "gui/Animation.h"
#include <algorithm>

namespace gui {

void Animation::play(const AnimationClip& clip){
    this -> clip = &clip;
    time = 0.0f;
}

void Animation::advance(float dt) {
    time += dt;
}

const Frame& Animation::currentFrame() const {
    std::size_t index = 0;
    if (clip -> fps > 0.0f) {
        index = static_cast<std::size_t>(clip -> fps * time);
    }
    if (clip -> loop) {
        index = index % clip -> frames.size(); //cause 20th frame of a 5 frame loop doesn't exist
    } else {
        index = std::min(index, clip -> frames.size() - 1);
    }
    return clip -> frames[index];
}

bool Animation::isDone() const {
    if (clip == nullptr){return true;}
    if (clip -> loop){return false;}
    return clip -> fps * time >= static_cast<float>(clip -> frames.size());
}

bool Animation::hasPlayedOnce() const {
    if (clip == nullptr) { return true; }
    return time * clip -> fps >= static_cast<float>(clip -> frames.size());
}

const AnimationClip* Animation::getClip() const {
    return clip;
}

} // namespace gui
