#include "MarioMusicBoard.hpp"

#include "imgui.h"
#include "decomp/seq_ids.h"
#include "libsm64.h"

#include <cstring>

namespace Mod::Mario {

    static bool s_open = false;

    struct MusicEntry {
        const char* name;
        int         seqId;
    };

    static const MusicEntry s_music[] = {
        #define ENTRY(x) { #x, (int)(x) },
        ENTRY(SEQ_EVENT_CUTSCENE_COLLECT_STAR)
        ENTRY(SEQ_MENU_TITLE_SCREEN)
        ENTRY(SEQ_LEVEL_GRASS)
        ENTRY(SEQ_LEVEL_INSIDE_CASTLE)
        ENTRY(SEQ_LEVEL_WATER)
        ENTRY(SEQ_LEVEL_HOT)
        ENTRY(SEQ_LEVEL_BOSS_KOOPA)
        ENTRY(SEQ_LEVEL_SNOW)
        ENTRY(SEQ_LEVEL_SLIDE)
        ENTRY(SEQ_LEVEL_SPOOKY)
        ENTRY(SEQ_EVENT_PIRANHA_PLANT)
        ENTRY(SEQ_LEVEL_UNDERGROUND)
        ENTRY(SEQ_MENU_STAR_SELECT)
        ENTRY(SEQ_EVENT_POWERUP)
        ENTRY(SEQ_EVENT_METAL_CAP)
        ENTRY(SEQ_EVENT_KOOPA_MESSAGE)
        ENTRY(SEQ_LEVEL_KOOPA_ROAD)
        ENTRY(SEQ_EVENT_HIGH_SCORE)
        ENTRY(SEQ_EVENT_MERRY_GO_ROUND)
        ENTRY(SEQ_EVENT_RACE)
        ENTRY(SEQ_EVENT_CUTSCENE_STAR_SPAWN)
        ENTRY(SEQ_EVENT_BOSS)
        ENTRY(SEQ_EVENT_CUTSCENE_COLLECT_KEY)
        ENTRY(SEQ_EVENT_ENDLESS_STAIRS)
        ENTRY(SEQ_LEVEL_BOSS_KOOPA_FINAL)
        ENTRY(SEQ_EVENT_CUTSCENE_CREDITS)
        ENTRY(SEQ_EVENT_SOLVE_PUZZLE)
        ENTRY(SEQ_EVENT_TOAD_MESSAGE)
        ENTRY(SEQ_EVENT_PEACH_MESSAGE)
        ENTRY(SEQ_EVENT_CUTSCENE_INTRO)
        ENTRY(SEQ_EVENT_CUTSCENE_VICTORY)
        ENTRY(SEQ_EVENT_CUTSCENE_ENDING)
        ENTRY(SEQ_MENU_FILE_SELECT)
        ENTRY(SEQ_EVENT_CUTSCENE_LAKITU)
        #undef ENTRY
    };

    static constexpr int s_musicCount = (int)(sizeof(s_music) / sizeof(s_music[0]));

    void renderMusicBoardButton() {
        if (ImGui::Button("Music Board"))
            s_open = true;
    }

    void renderMusicBoard() {
        if (!s_open) return;

        ImGui::SetNextWindowSize(ImVec2(420, 520), ImGuiCond_FirstUseEver);
        if (!ImGui::Begin("Mario Music Board", &s_open)) {
            ImGui::End();
            return;
        }

        static int fadeFrames = 0;
        ImGui::SetNextItemWidth(120);
        ImGui::InputInt("Fade frames", &fadeFrames);
        if (fadeFrames < 0) fadeFrames = 0;

        if (ImGui::Button("Stop")) {
            sm64_stop_background_music(sm64_get_current_background_music());
        }
        ImGui::SameLine();
        if (ImGui::Button("Fade out")) {
            sm64_fadeout_background_music(sm64_get_current_background_music(), (uint16_t)(fadeFrames ? fadeFrames : 60));
        }

        static char filter[128] = "";
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputText("##search", filter, sizeof(filter));
        ImGui::Separator();

        ImGui::BeginChild("##music");
        for (int i = 0; i < s_musicCount; i++) {
            if (filter[0] && !strstr(s_music[i].name, filter))
                continue;
            if (ImGui::Button(s_music[i].name, ImVec2(-FLT_MIN, 0))) {
                // seqArgs = (priority << 8) | seqId
                sm64_play_music(0, (uint16_t)((4 << 8) | s_music[i].seqId), (uint16_t)fadeFrames);
            }
        }
        ImGui::EndChild();

        ImGui::End();
    }

}
