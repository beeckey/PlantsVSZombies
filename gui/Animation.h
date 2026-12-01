#ifndef PVZ_GUI_ANIMATION_H
#define PVZ_GUI_ANIMATION_H

#include "gui/TextureAtlas.h"

namespace gui {

// Plays one AnimationClip: keeps the time since it started and says which frame to show now.
// Every view has one; it switches clips with play() (walk -> eat -> death).
// It only points to the clip: the clips live in the TextureAtlas, which outlives every view.
class Animation {
public:
    // Starts this clip from its first frame (also when it was already playing: e.g. "shoot" for every pea).
    void play(const AnimationClip& clip);
    // dt: real seconds since the last frame (from the Stopwatch).
    void advance(float dt);

    // The frame to show now: time * fps, wrapped around for a looping clip, the last frame for a one-off
    // clip that has finished, always the first frame when fps is 0 (a single image).
    [[nodiscard]] const Frame& currentFrame() const;
    // A one-off clip (loop false) that has shown its last frame. A looping clip is never done.
    [[nodiscard]] bool isDone() const;
    // True once every frame was shown at least once, also for a looping clip ("shoot" is marked as looping,
    // but a plant plays it once per pea).
    [[nodiscard]] bool hasPlayedOnce() const;
    // Which clip is playing (nullptr before the first play), e.g. to not restart "walk" while walking.
    [[nodiscard]] const AnimationClip* getClip() const;

private:
    const AnimationClip* clip = nullptr;
    float time = 0.0f;
};

} // namespace gui

#endif // PVZ_GUI_ANIMATION_H
