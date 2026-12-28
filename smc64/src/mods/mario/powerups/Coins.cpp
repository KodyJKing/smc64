#include "engine/halo1.hpp"
#include "../MarioShieldRegen.hpp"
#include "libsm64.h"
#include "decomp/sm64.h"
#include "decomp/audio_defines.h"
#include "Coins.hpp"

#define COIN_RESOURCE_PATH "smc64\\coin\\coin"
#define COIN_RED_RESOURCE_PATH "smc64\\coin\\coin_red"
#define COIN_BLUE_RESOURCE_PATH "smc64\\coin\\coin_blue"

namespace Mod::Mario::Coins {
    
    static uint32_t pendingCoinSounds = 0;
    static uint32_t coinSoundCooldown = 0;
    const float kCoinShieldRegenAmount = 0.2f;
    
    uint32_t getCoinValue(uint32_t coinHandle) {
        auto entity = Engine::getEntityPointer(coinHandle);
        if (!entity) return 0;
        if (entity->fromResourcePath(COIN_RESOURCE_PATH))      return 1;
        if (entity->fromResourcePath(COIN_RED_RESOURCE_PATH))  return 2;
        if (entity->fromResourcePath(COIN_BLUE_RESOURCE_PATH)) return 5;
        return 0;
    }

    void handleCollectCoin(uint32_t playerHandle, uint32_t coinHandle) {
        uint32_t coinValue = getCoinValue(coinHandle);
        if (coinValue > 0) {
            Mod::Mario::regenerateShield(playerHandle, kCoinShieldRegenAmount * coinValue, false);
            pendingCoinSounds += coinValue;
        }
    }

    void tickSound() {
        if (coinSoundCooldown > 0) {
            coinSoundCooldown--;
        }
        if (pendingCoinSounds > 0 && coinSoundCooldown == 0) {
            sm64_play_sound_global(SOUND_GENERAL_COIN);
            pendingCoinSounds--;
            coinSoundCooldown = 2; // cooldown to prevent rapid firing of coin sounds
        }
    }

}
