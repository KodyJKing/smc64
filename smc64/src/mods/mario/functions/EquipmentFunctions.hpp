#pragma once
#include "engine/halo1.hpp"

namespace Mod::Mario {
    void removeEquipmentEntity(Engine::Entity* entity);
    uint32_t spawnEquipment(const std::string &resourcePath, Vec3 position);
}
