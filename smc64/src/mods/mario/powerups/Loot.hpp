#pragma once

#include "engine/halo1.hpp"
#include "math/Math.hpp"
#include <map>
#include <vector>

namespace Mod::Mario::Loot {
    struct LootEvent {
        uint32_t victimHandle;
        int16_t hitBoneIndex;
        Engine::DamageEvent* event;
        //
        uint32_t attackerHandle;
    };
    const char* randomLoot(LootEvent& event);
    void dropLoot(LootEvent &event);
}
