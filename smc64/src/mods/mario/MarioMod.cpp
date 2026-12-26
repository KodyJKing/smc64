#include "MarioMod.hpp"
#include "spark/hook/Hooks.hpp"
#include "spark/RenderBuses.hpp"
#include "spark/mod/ImGuiBridge.hpp"
#include "Mario.hpp"
#include "engine/halo1.hpp"
#include "level-edit/MarioLevelEdit.hpp"
#include "MarioChiefPose.hpp"
#include "MarioWeaponPose.hpp"
#include "MarioPauseTab.hpp"
#include "spark/events/TeleportPlayer.hpp"
#include "functions/TeleportMario.hpp"
#include "functions/MarioModelSwap.hpp"

// #define DEBUG_MARIO_MOD 1

#ifdef DEBUG_MARIO_MOD
    #define LOG(x) std::cout << "[MarioMod] " << x << std::endl;
#else
    #define LOG(x) ;
#endif

void MarioMod::init() {
    using Bus = Spark::EventBus<void>;

    if (!Mod::Mario::checkRom()) {
        LOG("SM64 ROM file not found. Mario mod will not be initialized.");
        return;
    }

    // Initialize Mario state first — sm64_global_init, geometry buffers, etc.
    // must all be complete before any hook can fire update().
    Mod::Mario::init(modId_);

    // Initialize Mario model handlers.
    Mod::Mario::MarioModel::addHandlers(modId_);
    Mod::Mario::MarioWeaponPose::addHandlers(modId_);

    Spark::LoadCheckpoint::addHandler(modId_, +[](void*, auto next) {
        LOG("LoadCheckpoint handler called, deinitializing Mario state.");
        Mod::Mario::deinitMario();
        next();
    }, nullptr);

    Spark::UpdateEntity::addHandler(modId_, +[](void*, auto next, uint32_t entityHandle) {
        bool isCoin = false;
        auto entity = Engine::getEntityPointer(entityHandle);
        if (entity && entity->fromResourcePath("smc64\\coin\\coin")) {
            isCoin = true;
        }
        Vec3 oldAngularVelocity = entity ? entity->angularVelocity : Vec3{0.0f, 0.0f, 0.0f};
        uint64_t result = next(entityHandle);
        if (isCoin && entity) {
            float angularVelocityLength = entity->angularVelocity.length();
            float oldAngularVelocityLength = oldAngularVelocity.length();
            if (angularVelocityLength < 0.1f) {
                entity->angularVelocity = entity->angularVelocity.normalize() * 0.1f;
            } else if (angularVelocityLength > oldAngularVelocityLength) {
                float dl = angularVelocityLength - oldAngularVelocityLength;
                angularVelocityLength += dl * 5.0f;
                entity->angularVelocity = entity->angularVelocity.normalize() * angularVelocityLength;
            }
        }
        return result;
    }, nullptr);

    Spark::UpdateAllEntities::addHandler(modId_, +[](void*, auto next) {
        Mod::Mario::update();
        next();
    }, nullptr);

    Spark::RenderEntity::addHandler(modId_, +[](void*, auto next, Engine::RenderEntityRequest* request) {
        Spark::Mod::syncImGuiContext();
        bool skip = false;

        auto entity = request && Engine::entityValid(request->entityHandle) ? Engine::getEntityPointer(request->entityHandle) : nullptr;

        auto tagContains = [&](const char* substring) {
            if (request && Engine::entityValid(request->entityHandle)) {
                const char* tagPath = entity ? entity->getTagResourcePath() : "";
                if (strstr(tagPath, substring) != nullptr) {
                    return true;
                }
            }
            return false;
        };

        bool isCyborg = tagContains("cyborg");
        bool isMario  = tagContains("mario");

        if (isCyborg) {
            Spark::ObjectSetScale::original(request->entityHandle, 0.4f, 0);
            if (entity->health < 0.0f) skip = true;
        }

        if (Mod::Mario::marioInControl() || Mod::Mario::marioDead()) {
            // mario.weap rendition of Mario should render
            if (isCyborg) skip = true;
        } else {
            // cyborg.bipd rendition of Mario should render
            if (isMario) skip = true;
        }

        if (!skip) {
            next(request);
        }

        Mod::Mario::MarioModel::renderEntity(request, Spark::RenderEntity::original);
    }, nullptr);

    Spark::onRenderDebugWorld.addHandler(modId_, +[](void*, Bus::Cursor next) {
        Spark::Mod::syncImGuiContext();
        Mod::Mario::debugRender();
        next();
    }, nullptr);

    Spark::onRenderPauseMenuTabs.addHandler(modId_, +[](void*, Bus::Cursor next) {
        Spark::Mod::syncImGuiContext();
        Mod::Mario::renderPauseMenuTab();
        next();
    }, nullptr);

    Mod::Mario::LevelEdit::initHandlers(modId_);
    Mod::Mario::MarioChiefPose::initHandlers(modId_);

    // Teleport player handler:
    Spark::teleportPlayer.addHandler(modId_, +[](void*, Vec3 position) {
        Mod::Mario::teleportMario(position);
    });

    Spark::EntityVsEntityCollision::addHandler(modId_, +[](void*, auto next, uint32_t flags, uint32_t otherEntityHandle, Vec3* pos, float radius, float param_5, float param_6, uint32_t entityHandle, void* p8) {
        uint32_t playerHandle = Engine::getPlayerHandle();
        if (entityHandle == playerHandle || otherEntityHandle == playerHandle) {
            // We do our own entity collision for Mario. Skip the engine's for bipeds to keep Mario from pushing them through walls.
            // Note for future: A better approach may be to integrate the two engine's
            // positional solving so Mario can push entities without pushing them through obstacles.
            auto otherHandle = entityHandle == playerHandle ? otherEntityHandle : entityHandle;
            auto otherEntity = Engine::getEntityPointer(otherHandle);
            if (otherEntity && otherEntity->entityCategory == Engine::EntityCategory_Biped)
                return;
        }
        next(flags, otherEntityHandle, pos, radius, param_5, param_6, entityHandle, p8);
    }, nullptr);

    // Patch engine bug: IK does not preserve bone scales. Always overwrites them to 1.0f.
    Spark::ApplyInverseKinematics::addHandler(modId_, +[](void*, auto next, uint32_t entityHandle, char* markerName, uint32_t targetEntityHandle, char* targetMarkerName, Engine::Transform* boneTransforms) {

        // Save bone scales before calling original IK function.
        static float savedBoneScales[1024] = {0};
        int boneCount = 0;
        Engine::Transform* bones = nullptr;
        auto entity = Engine::getEntityPointer(entityHandle);
        if (entity) {
            boneCount = entity->worldBones.count();
            bones = entity->worldBones.get(entity, 0);
            for (int i = 0; i < boneCount; ++i) 
                savedBoneScales[i] = bones[i].w;
        }
        
        next(entityHandle, markerName, targetEntityHandle, targetMarkerName, boneTransforms);

        // Restore bone scales.
        if (entity) {
            for (int i = 0; i < boneCount; ++i)
                bones[i].w = savedBoneScales[i];
        }
    }, nullptr);

    Mod::Mario::swapCyborgModels(false); 
}

void MarioMod::free() {

    // // Restore Cheif size to 1.0f;
    // {
    //     auto playerHandle = Engine::getPlayerHandle();
    //     if (playerHandle != 0xFFFFFFFF) 
    //         Spark::ObjectSetScale::original(playerHandle, 1.0f, 0);
    // }
    
    Mod::Mario::swapCyborgModels(true);
    
    if (!Mod::Mario::checkRom(false)) {
        LOG("SM64 ROM file not found. Mario mod was not initialized, skipping free().");
        return;
    }

    Mod::Mario::free();
}
