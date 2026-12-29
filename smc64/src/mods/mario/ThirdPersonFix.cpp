#include "engine/halo1.hpp"
#include "spark/hook/Hooks.hpp"
#include "MarioSkeleton.hpp"
#include "MarioState.hpp"
#include <unordered_map>

#define DEBUG_THIRD_PERSON_FIX

#ifdef DEBUG_THIRD_PERSON_FIX
#include <iostream>
#include "ThirdPersonFix.hpp"
#define LOG(X) std::cout << "[ThirdPersonFix] " << X << std::endl;
#else
#define LOG(X)
#endif

namespace Mod::Mario::ThirdPersonFix {

    std::unordered_map<std::string, float> spreadValues = {
        {"weapons\\shotgun\\pellet", 4.0f},
        {"weapons\\assault rifle\\bullet", 0.6f},
    };

    void patchParticleCameraMode(bool restore) {
        // Compare Effect.Event.Particle.cameraMode
        // halo1.dll+B253DB - 66 83 7F 04 02        - cmp word ptr [rdi+04],02 (third-person)
        // ->
        // halo1.dll+B253DB - 66 83 7F 04 02        - cmp word ptr [rdi+04],01 (first-person)

        auto address = reinterpret_cast<uintptr_t>(GetModuleHandleA("halo1.dll")) + 0xB253DB;
        DWORD oldProtect;
        if (!VirtualProtect(reinterpret_cast<void*>(address), 5, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            return;
        }

        auto patch = reinterpret_cast<uint8_t*>(address);
        uint8_t mode = restore ? 0x02 : 0x01;
        patch[4] = mode;

        DWORD ignored;
        VirtualProtect(reinterpret_cast<void*>(address), 5, oldProtect, &ignored);
        FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(address), 5);

        // halo1.dll+B25E5D - 66 41 83 F9 01        - cmp r9w,01          ; Compare camera mode
        // halo1.dll+B25E62 - 74 28                 - je halo1.dll+B25E8C ; Jump if first-person
        // ->
        // halo1.dll+B25E5D - 66 41 B9 02 00        - mov r9w,0002 ; Set camera mode to third-person
        // halo1.dll+B25E62 - 90 90                 - nop; nop

        address = reinterpret_cast<uintptr_t>(GetModuleHandleA("halo1.dll")) + 0xB25E5D;
        if (!VirtualProtect(reinterpret_cast<void*>(address), 7, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            return;
        }

        patch = reinterpret_cast<uint8_t*>(address);
        if (restore) {
            patch[0] = 0x66;
            patch[1] = 0x41;
            patch[2] = 0x83;
            patch[3] = 0xF9;
            patch[4] = 0x01;
            patch[5] = 0x74;
            patch[6] = 0x28;
        } else {
            patch[0] = 0x66;
            patch[1] = 0x41;
            patch[2] = 0xB9;
            patch[3] = 0x02;
            patch[4] = 0x00;
            patch[5] = 0x90;
            patch[6] = 0x90;
        }

        VirtualProtect(reinterpret_cast<void*>(address), 7, oldProtect, &ignored);
        FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(address), 7);
    }

    void registerHandlers(Spark::ModId modId) {
        patchParticleCameraMode(false);
        
        // Suppress flares on player-held weapons (they render in the wrong place in third-person view)
        Spark::UpdateFlareTransform::addHandler(modId, +[](void* /*ctx*/, auto next, uint32_t flareHandle) {
            auto entry = Engine::getFlareEntry(flareHandle);
            if (entry && entry->mountEntityHandle != NULL_HANDLE) {
                if (entry->mountEntityHandle == Engine::getPlayerHeldWeaponHandle()) {
                    return;
                }
            }
            next(flareHandle);
        }, nullptr);

        Spark::SpawnObject::addHandler(modId, +[](void* /*ctx*/, auto next, Engine::SpawnObjectArgs* options, uint32_t flags, uint64_t param_3, uint64_t param_4) -> uint32_t {
            auto playerHandle = Engine::getPlayerHandle();
            if (playerHandle == NULL_HANDLE) return next(options, flags, param_3, param_4);
            if (options->ownerEntityHandle != playerHandle) return next(options, flags, param_3, param_4);
            if (!Mario::marioInControl()) return next(options, flags, param_3, param_4);

            bool isViewAligned = options->unknown1 & 4; // Low confidence label for flag.
            if (!isViewAligned) return next(options, flags, param_3, param_4);

            // Correct spawn position.
            Vec3 spawnPosition = options->spawnPosition;
            auto camera = Engine::getPlayerCameraPointer();
            if (camera && Memory::isAllocated(camera)) {
                // Reference point for choosing depth along look axis.
                Vec3 depthReference = options->spawnPosition;
                auto leftHand = Mario::getMarioBonePointerByName("left_hand");
                if (leftHand && Memory::isAllocated(leftHand)) {
                    depthReference = leftHand->pos;
                }
                
                float depth = (depthReference - camera->pos).dot(camera->fwd.normalize());
                spawnPosition = camera->pos + camera->fwd.normalize() * depth;
            }

            options->spawnPosition = spawnPosition;
            uint32_t projectileHandle = next(options, flags, param_3, param_4);

            // Correct direction.
            auto projectile = Engine::getEntityPointer(projectileHandle);
            if (projectile && Memory::isAllocated(projectile)) {
                if (camera && Memory::isAllocated(camera)) {
                    projectile->pos = spawnPosition;

                    Vec3 fwd = camera->fwd.normalize();

                    auto projectileTag = projectile->tag();
                    if (projectileTag) {
                        auto resourcePath = projectileTag->getResourcePath();
                        if (resourcePath && spreadValues.contains(resourcePath)) {
                            float spread = spreadValues[resourcePath];
                            Vec3 random = Vec3::randomGaussian(spread * 0.01f);
                            fwd = (fwd + random).normalize();
                        }
                    }

                    float speed = projectile->vel.length();
                    projectile->vel = fwd * speed;
                }
            }

            return projectileHandle;
        }, nullptr);
    }

    void free() {
        patchParticleCameraMode(true);
    }

}
