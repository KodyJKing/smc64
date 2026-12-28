#include "engine/halo1.hpp"
#include "../MarioShieldRegen.hpp"

namespace Mod::Mario::Coins {
    uint32_t getCoinValue(uint32_t coinHandle);
    void handleCollectCoin(uint32_t playerHandle, uint32_t coinHandle);
    void tickSound();
}
