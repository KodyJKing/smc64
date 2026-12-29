#include "engine/halo1.hpp"
#include "engine/entity/entity_engine_functions.hpp"
#include "spark/hook/Hooks.hpp"
#include "libsm64.h"
#include "decomp/sm64.h"
#include "decomp/audio_defines.h"
#include "mods/mario/MarioShieldRegen.hpp"
#include "PowderKeg.hpp"
#include "../functions/EquipmentFunctions.hpp"
#include "../MarioState.hpp"
#include "math/Math.hpp"
#include "Loot.hpp"
#include "Coins.hpp"
#include "Shell.hpp"

#define COIN_RESOURCE_PATH "smc64\\coin\\coin"
#define COIN_RED_RESOURCE_PATH "smc64\\coin\\coin_red"
#define COIN_BLUE_RESOURCE_PATH "smc64\\coin\\coin_blue"

#define COIN_VALUE 1
#define COIN_RED_VALUE 2
#define COIN_BLUE_VALUE 5

namespace Mod::Mario::Equipment {
    
    const float kMinAngularVelocity = 0.1f;
    const float kAngularVelocityBoostFactor = 10.0f;

    bool handleEquipmentPickup(uint32_t bipedHandle, uint32_t equipmentHandle) {
        auto equipment = Engine::getEntityPointer(equipmentHandle);
        if (!equipment) return false;
        if (equipment->fromResourcePath(POWDER_KEG_RESOURCE_PATH)) {
            Mod::Mario::PowderKeg::setKegEquiped(true);
            return true;
        }
        if (equipment->fromResourcePath(SHIELD_RESOURCE_PATH)) {
            Mod:Mario::Shell::putMarioOnShell();
            return true;
        }
        
        auto coinValue = Coins::getCoinValue(equipmentHandle);
        if (coinValue > 0) {
            Mod::Mario::Coins::handleCollectCoin(bipedHandle, equipmentHandle);
            return true;
        }
        return false;
    }

    bool shouldForceRotation(uint32_t entityHandle) {
        auto entity = Engine::getEntityPointer(entityHandle);
        if (!entity) return false;
        return Coins::getCoinValue(entityHandle) > 0
            || entity->fromResourcePath(POWDER_KEG_RESOURCE_PATH);
    }

    void onEntityDie(uint32_t entityHandle, Engine::DamageEvent& damageEvent, int16_t hitBoneIndex) {
        auto entity = Engine::getEntityPointer(entityHandle);
        if (!entity) return;

        // // Drop loot.
        // const float zOffset = 0.5f;
        // const float velocityScale = 0.05f;
        // Vec3 spawnPos = entity->pos + Vec3{0.0f, 0.0f, zOffset};
        Loot::LootEvent event{};
        event.attackerHandle = Engine::getPlayerHandle();
        event.victimHandle = entityHandle;
        event.hitBoneIndex = hitBoneIndex;
        event.event = &damageEvent;
        // auto lootResourcePath = Loot::randomLoot(event);
        // auto handle = spawnEquipment(lootResourcePath, spawnPos);
        // auto spawned = Engine::getEntityPointer(handle);
        // if (spawned) {
        //     Vec3 boost = Vec3::randomGaussian(0.5f);
        //     boost.z = std::abs(boost.z);
        //     spawned->vel = (boost + damageEvent.hitDirection) * velocityScale;
        //     spawned->vel.z = 0.05f;
        // }
        Loot::dropLoot(event);
    }

    void initHandlers(Spark::ModId modId_) {

        Spark::UpdateEntity::addHandler(modId_, +[](void*, auto next, uint32_t entityHandle) {
            bool forceRotation = shouldForceRotation(entityHandle);
            auto entity = Engine::getEntityPointer(entityHandle);
            Vec3 oldAngularVelocity = entity ? entity->angularVelocity : Vec3{0.0f, 0.0f, 0.0f};
            uint64_t result = next(entityHandle);
            if (forceRotation && entity) {
                float angularVelocityLength = entity->angularVelocity.length();
                float oldAngularVelocityLength = oldAngularVelocity.length();
                if (angularVelocityLength < 0.001f) {
                    entity->angularVelocity = Vec3{0.0f, 0.0f, kMinAngularVelocity};
                } else if (angularVelocityLength < kMinAngularVelocity) {
                    entity->angularVelocity = entity->angularVelocity.normalize() * kMinAngularVelocity;
                } else if (angularVelocityLength > oldAngularVelocityLength) {
                    float dl = angularVelocityLength - oldAngularVelocityLength;
                    angularVelocityLength += dl * kAngularVelocityBoostFactor;
                    entity->angularVelocity = entity->angularVelocity.normalize() * angularVelocityLength;
                }
            }

            return result;
        }, nullptr);

        Spark::HandlePlayerEquipmentCollision::addHandler(modId_, +[](void*, auto next, uint32_t bipedHandle, uint32_t equipmentHandle) {
            uint32_t playerHandle = Engine::getPlayerHandle();
            if (bipedHandle == playerHandle) {
                if (handleEquipmentPickup(bipedHandle, equipmentHandle)) {
                    Engine::killEntity(equipmentHandle);
                    return TRUE;
                }
            }
            return next(bipedHandle, equipmentHandle);
        }, nullptr);

        Spark::UpdateAllEntities::addHandler(modId_, +[](void*, auto next) {
            Coins::tick();
            return next();
        }, nullptr);

        Spark::DamageEntity::addHandler(modId_, +[](void*, auto next, Engine::DamageEvent* event, uint32_t entityHandle, uint16_t unk1, uint16_t unk2, int16_t hitBoneIndex, uint64_t unk3) {
            auto entity = Engine::getEntityPointer(entityHandle);
            if (!entity) return next(event, entityHandle, unk1, unk2, hitBoneIndex, unk3);
            bool wasAlive = entity->health > 0;
            next(event, entityHandle, unk1, unk2, hitBoneIndex, unk3);
            bool isAlive = entity->health > 0;
            if (wasAlive && !isAlive) onEntityDie(entityHandle, *event, hitBoneIndex);
        }, nullptr, -99 /* Run after other damage hooks. */);

    }

}
