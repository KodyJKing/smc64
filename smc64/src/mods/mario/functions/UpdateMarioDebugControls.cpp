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
#include "EquipmentFunctions.hpp"

namespace Mod::Mario {

    static void spawnEquipment() {
        auto handle = Mod::Mario::spawnEquipment(
            "smc64\\coin\\coin",
            // "smc64\\powder_keg\\powder_keg",
            Mario::getMarioPositionInHaloCoords() + Vec3{ 0.0f, 0.0f, 1.0f }
        );

        auto entity = Engine::getEntityPointer(handle);
        if (!entity) return;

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
            spawnEquipment();
            // sm64_set_mario_action_arg(marioId, ACT_CRAZY_BOX_BOUNCE, 0);
        }
    }

}
