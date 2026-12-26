#include "MarioFunctions.hpp"
#include "MarioToCheif.hpp"
#include "../MarioState.hpp"
#include "decomp/sm64.h"
#include "decomp/audio_defines.h"
#include "engine/halo1.hpp"
#include "spark/input/Bindings.hpp"
#include <windows.h>
#include "../powerups/PowderKeg.hpp"
#include "spark/hook/Hooks.hpp"

namespace Mod::Mario {

    static void spawnEquipment(const std::string& resourcePath, Vec3 position) {
        if (resourcePath.empty()) return;

        auto resourcePathCstr = resourcePath.c_str();
        auto tag = Engine::findTag(resourcePathCstr, "eqip");
        if (!tag) return;

        Engine::SpawnObjectArgs args{0};
        args.objectTagId = tag->tagID;
        args.spawnPosition = position;
        args.ownerEntityHandle = NULL_HANDLE;
        
        args.unknown1 = 0;
        args.unknown2 = 0;
        args.unknown3 = 0xFFFFFFFF;
        args.unknown4 = 0;
        args.unknown5 = 3;

        uint32_t flags = 3;

        auto handle = Spark::SpawnObject::dispatch(&args, flags, 0, 0);

        auto entity = Engine::getEntityPointer(handle);
        if (!entity) {
            Beep(1440, 50);
            Beep(1440, 50);
            return;
        }

        entity->pos = position + Vec3{ 0.0f, 0.0f, 0.1f };
        entity->vel = Vec3{ 0.0f, 0.0f, 0.0f };
        entity->angularVelocity = Vec3{ 0.0f, 0.0f, 0.1f };
    }

    void updateMarioDebugControls() {
        if (GetAsyncKeyState(VK_F3) & 1) enableMario = !enableMario;
        if (GetAsyncKeyState(VK_F4) & 1) {
            possessMario = !possessMario;
            if (possessMario) marioToCheif();
        }

        static unsigned char debug1WasPressed = false;
        if (Spark::Input::actionPressed("mario:debug1", &debug1WasPressed)) {
            sm64_set_mario_action_arg(marioId, ACT_RIDING_SHELL_GROUND, 0);
            
            // sm64_set_mario_state(marioId, marioState.flags | MARIO_WING_CAP);
            // sm64_set_mario_action(marioId, ACT_FLYING_TRIPLE_JUMP);
            
            // sm64_set_mario_action(marioId, ACT_VERTICAL_WIND);
            
            // sm64_set_mario_action(marioId, ACT_HOLD_IDLE);
            
            // sm64_set_mario_velocity(marioId, 0, 150, 0);
            
            // sm64_set_mario_action(marioId, ACT_GROUND_BONK);
        }
        
        static unsigned char debug2WasPressed = false;
        if (Spark::Input::actionPressed("mario:debug2", &debug2WasPressed)) {
            // toggle keg
            Mod::Mario::PowderKeg::setKegEquiped(!Mod::Mario::PowderKeg::isKegEquiped());
        }
        
        static unsigned char debug3WasPressed = false;
        if (Spark::Input::actionPressed("mario:debug3", &debug3WasPressed)) {
            spawnEquipment("smc64\\coin\\coin", Mario::getMarioPositionInHaloCoords());
            // sm64_set_mario_action_arg(marioId, ACT_CRAZY_BOX_BOUNCE, 0);
        }
    }

}
