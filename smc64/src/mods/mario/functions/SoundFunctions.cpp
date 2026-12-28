#include "spark/hook/Hooks.hpp"

namespace Mod::Mario::Sound {

    void playSoundImpulse(const char* soundResourcePath, float scale) {
        auto tag = Engine::findTag(soundResourcePath, "snd!");
        if (!tag) return;
        Spark::SoundImpulseStart::original(tag->tagID, 0xFFFFFFFF, scale);
    }

}
