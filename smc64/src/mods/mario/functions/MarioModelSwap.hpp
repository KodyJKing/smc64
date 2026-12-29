#pragma once

#include "engine/halo1.hpp"
#include "engine/map/schema/reference.hpp"

namespace Mod::Mario {

    const char* kCyborgTagPath = "characters\\cyborg\\cyborg";
    const char* kCyborgUnarmedTagPath = "characters\\cyborg\\cyborg_unarmed";
    const char* kMarioCyborgModelTagPath = "characters\\cyborg\\mario_cyborg";
    const char* kCyborgModelTagPath = "characters\\cyborg\\cyborg";

    static void swapModels(
        const char* tagPath,
        const char* modelTagPath
    ) {
        auto cyborgStruct = Engine::Map::getTagStructure("bipd", tagPath);
        if (!cyborgStruct.valid()) return;
    
        auto marioCyborgModelTag = Engine::Map::findTag("mod2", modelTagPath);
        if (!marioCyborgModelTag) return;
        
        auto modelField = cyborgStruct
            .getFieldRef("unit").getStructure()
            .getFieldRef("object").getStructure()
            .getFieldRef("model");
    
        Engine::Map::TagReference* pModel = (Engine::Map::TagReference*)modelField.address;
        if (!pModel) return;
    
        pModel->tagHandle = marioCyborgModelTag->tagHandle;
    }

    static void swapCyborgModels(bool restore) {
        if (restore) {
            swapModels(kCyborgTagPath, kCyborgModelTagPath);
            swapModels(kCyborgUnarmedTagPath, kCyborgModelTagPath);
        } else {
            swapModels(kCyborgTagPath, kMarioCyborgModelTagPath);
            swapModels(kCyborgUnarmedTagPath, kMarioCyborgModelTagPath);
        }
    }

}
