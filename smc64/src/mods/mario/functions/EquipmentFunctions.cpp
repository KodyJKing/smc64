#include "EquipmentFunctions.hpp"
#include "engine/halo1.hpp"
#include "spark/hook/Hooks.hpp"

namespace Mod::Mario {

    void removeEquipmentEntity(Engine::Entity* entity) {
        // In liu of a propery way to do this, just teleport the entity way under the map.
        if (entity) {
            entity->pos.y = -1000.0f;
        }
    }

    uint32_t spawnEquipment(const std::string& resourcePath, Vec3 position) {
        if (resourcePath.empty()) return NULL_HANDLE;

        auto resourcePathCstr = resourcePath.c_str();
        auto tag = Engine::findTag(resourcePathCstr, "eqip");
        if (!tag) return NULL_HANDLE;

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
        if (!entity) return NULL_HANDLE;

        entity->pos = position;
        return handle;
    }

}
