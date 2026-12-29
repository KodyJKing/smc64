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

    static float pendingShieldRegenAmount = 0.0f;
    const float kShieldRegenRate = 0.2f / 32.0f; // Units: Shield per tick.
    const float kMaxPendingShieldRegenAmount = 1.0f;

    
    uint32_t getCoinValue(uint32_t coinHandle) {
        auto entity = Engine::getEntityPointer(coinHandle);
        if (!entity) return 0;
        if (entity->fromResourcePath(COIN_RESOURCE_PATH))      return 1;
        if (entity->fromResourcePath(COIN_RED_RESOURCE_PATH))  return 2;
        if (entity->fromResourcePath(COIN_BLUE_RESOURCE_PATH)) return 5;
        return 0;
    }

    float getHealthRegenFromCoin(uint32_t coinHandle) {
        auto entity = Engine::getEntityPointer(coinHandle);
        if (!entity) return 0.0f; // No regen if the coin entity is invalid.
        if (entity->fromResourcePath(COIN_BLUE_RESOURCE_PATH)) return 1.0 / 8.0f;
        return 0.0f;
    }

    float getShieldRegenOverTime(uint32_t coinHandle) {
        auto entity = Engine::getEntityPointer(coinHandle);
        if (!entity) return 0.0f; // No regen if the coin entity is invalid.
        if (entity->fromResourcePath(COIN_RED_RESOURCE_PATH)) return 1.0f;
        return 0.0f;
    }

    void heal(uint32_t playerHandle, float amount) {
        const float maxHealth = 1.0f;
        auto entity = Engine::getEntityPointer(playerHandle);
        if (!entity) return;
        entity->health += amount;
        if (entity->health > maxHealth) 
            entity->health = maxHealth;
    }

    void handleCollectCoin(uint32_t playerHandle, uint32_t coinHandle) {
        uint32_t coinValue = getCoinValue(coinHandle);
        if (coinValue > 0) {
            Mod::Mario::regenerateShield(playerHandle, kCoinShieldRegenAmount * coinValue, false);
            pendingCoinSounds += coinValue;

            pendingShieldRegenAmount += getShieldRegenOverTime(coinHandle);
            if (pendingShieldRegenAmount > kMaxPendingShieldRegenAmount) 
                pendingShieldRegenAmount = kMaxPendingShieldRegenAmount;

            heal(playerHandle, getHealthRegenFromCoin(coinHandle));
        }
    }

    void tick() {
        if (coinSoundCooldown > 0) coinSoundCooldown--;
        if (pendingCoinSounds > 0 && coinSoundCooldown == 0) {
            sm64_play_sound_global(SOUND_GENERAL_COIN);
            pendingCoinSounds--;
            coinSoundCooldown = 2; // cooldown to prevent rapid firing of coin sounds
        }

        if (pendingShieldRegenAmount > 0.0f) {
            float regenAmount = kShieldRegenRate;
            if (regenAmount > pendingShieldRegenAmount) regenAmount = pendingShieldRegenAmount;
            auto player = Engine::getPlayerEntity();
            Mod::Mario::regenerateShield(player, regenAmount, false);
            pendingShieldRegenAmount -= regenAmount;
            if (pendingShieldRegenAmount < 0.0f) pendingShieldRegenAmount = 0.0f;
        }
    }

}
