#include "gui/Animation.h"
#include "gui/TextureAtlas.h"
#include "logic/errors/ConfigError.h"
#include "tests/TestHelpers.h"

#include <exception>
#include <filesystem>
#include <fstream>
#include <string>

using gui::Animation;
using gui::AnimationClip;
using gui::TextureAtlas;
using tests::almostEqual;
using tests::check;

namespace {

// A made-up clip of 4 frames at 10 fps (0.1 s per frame); frame i is at x = 100 * i.
AnimationClip makeClip(bool loop, float fps = 10.0f) {
    AnimationClip clip;
    for (int i = 0; i < 4; ++i) {
        clip.frames.push_back(gui::Frame{0, sf::IntRect{{100 * i, 0}, {50, 50}}});
    }
    clip.fps = fps;
    clip.loop = loop;
    return clip;
}

int frameIndex(const Animation& animation) {
    return animation.currentFrame().rect.position.x / 100;
}

// ANIMATION ========================================================================================

void testFramesFollowTime() {
    const AnimationClip clip = makeClip(true);
    Animation animation;
    animation.play(clip);
    check(frameIndex(animation) == 0, "at the start: frame 0");
    animation.advance(0.05f);
    check(frameIndex(animation) == 0, "after 0.05 s: still frame 0");
    animation.advance(0.1f);
    check(frameIndex(animation) == 1, "after 0.15 s: frame 1");
    animation.advance(0.2f);
    check(frameIndex(animation) == 3, "after 0.35 s: frame 3");
}

void testLoopWrapsAround() {
    const AnimationClip clip = makeClip(true);
    Animation animation;
    animation.play(clip);
    animation.advance(0.45f); // frame 4 -> 0
    check(frameIndex(animation) == 0, "a loop starts again after the last frame");
    animation.advance(1.0f); // 1.45 s: frame 14 -> 2
    check(frameIndex(animation) == 2, "and keeps going round");
    check(!animation.isDone(), "a loop is never done");
}

void testOneOffStopsAtTheEnd() {
    const AnimationClip clip = makeClip(false);
    Animation animation;
    animation.play(clip);
    animation.advance(0.35f);
    check(frameIndex(animation) == 3 && !animation.isDone(), "0.35 s: the last frame, not done yet");
    animation.advance(0.1f);
    check(animation.isDone(), "0.45 s: done (all 4 frames were shown)");
    animation.advance(5.0f);
    check(frameIndex(animation) == 3, "a finished one-off clip stays on its last frame");
}

void testSingleImage() {
    const AnimationClip clip = makeClip(false, 0.0f);
    Animation animation;
    animation.play(clip);
    animation.advance(10.0f);
    check(frameIndex(animation) == 0, "fps 0 (a single image): always the first frame");
}

void testPlayRestarts() {
    const AnimationClip walk = makeClip(true);
    const AnimationClip shoot = makeClip(false);
    Animation animation;
    check(animation.getClip() == nullptr && animation.isDone(), "before play: no clip, done");
    animation.play(walk);
    animation.advance(0.25f);
    animation.play(shoot);
    check(animation.getClip() == &shoot, "play switches the clip");
    check(frameIndex(animation) == 0 && !animation.isDone(), "and starts it from frame 0");
    animation.advance(0.5f);
    animation.play(shoot);
    check(frameIndex(animation) == 0 && !animation.isDone(), "playing the same clip again restarts it (shoot per pea)");
}

// TEXTURE ATLAS (the real sprite pack) =============================================================

void testRealAtlas() {
    TextureAtlas atlas;
    try {
        atlas.load("assets/pvz_sprite_pack/pvz_atlas.json");
    } catch (const std::exception& error) {
        check(false, std::string("loading the sprite pack: ") + error.what());
        return;
    }
    const AnimationClip& walk = atlas.getClip("zombie_basic/walk");
    check(walk.loop && almostEqual(walk.fps, 12.0f), "zombie_basic/walk: a loop at 12 fps");
    check(almostEqual(walk.origin.x, 7.0f) && almostEqual(walk.origin.y, 138.0f), "its origin (7, 138): the feet, at the bottom of the frame");
    check(walk.groundDistance > 40.0f, "it has a ground distance");
    check(!walk.frames.empty() && walk.frames[0].rect.size.x == 100 && walk.frames[0].rect.size.y == 143,
          "its frames are 100 x 143");

    const AnimationClip& sunbank = atlas.getClip("ui/sunbank");
    check(sunbank.frames.size() == 1 && almostEqual(sunbank.fps, 0.0f) && almostEqual(sunbank.groundDistance, 0.0f),
          "ui/sunbank: a single image, no ground distance");
    check(sunbank.frames[0].page == 1, "on page 1");

    bool everyFrameFits = true;
    for (const char* name : {"sunflower/idle", "peashooter/shoot", "zombie_polevaulter/jump", "cherrybomb/fuse",
                             "projectile/firepea", "lawnmower/idle", "sun/idle", "effects/zombie_head"}) {
        const AnimationClip& clip = atlas.getClip(name);
        for (const gui::Frame& frame : clip.frames) {
            const sf::Vector2u size = atlas.getPage(frame.page).getSize();
            everyFrameFits = everyFrameFits && frame.rect.position.x + frame.rect.size.x <= static_cast<int>(size.x)
                             && frame.rect.position.y + frame.rect.size.y <= static_cast<int>(size.y);
        }
    }
    check(everyFrameFits, "the frames of several animations lie inside their texture page");

    bool unknown = false;
    try {
        (void)atlas.getClip("zombie_basic/dance");
    } catch (const logic::ConfigError& error) {
        unknown = error.getKey() == "zombie_basic/dance";
    }
    check(unknown, "an unknown animation: ConfigError with its name");
}

void testMissingAtlas() {
    TextureAtlas atlas;
    bool configError = false;
    try {
        atlas.load("assets/does_not_exist.json");
    } catch (const logic::ConfigError&) {
        configError = true;
    }
    check(configError, "a missing atlas file: ConfigError");
}

void testBrokenAtlas() {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "pvz_broken_atlas.json";
    {
        std::ofstream file{path};
        file << R"({ "pages": [], "animations": { "x/y": { "frames": [[0, 0, 0, 1, 1]], "loop": true, "origin": [0, 0] } } })";
    }
    TextureAtlas atlas;
    bool configError = false;
    try {
        atlas.load(path.string());
    } catch (const logic::ConfigError&) {
        configError = true;
    }
    check(configError, "an animation without fps: ConfigError (not a json exception)");
}

} // namespace

int main() {
    testFramesFollowTime();
    testLoopWrapsAround();
    testOneOffStopsAtTheEnd();
    testSingleImage();
    testPlayRestarts();
    testRealAtlas();
    testMissingAtlas();
    testBrokenAtlas();
    return tests::result();
}
