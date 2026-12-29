#include "Loot.hpp"
#include "engine/halo1.hpp"
#include "math/Math.hpp"
#include <map>
#include <vector>
#include "../functions/EquipmentFunctions.hpp"

namespace Mod::Mario::Loot {

    struct LootItem {
        float weight;
    };

    using ItemID = const char*;
    using LootTable = std::map<ItemID, LootItem>;
    using LootDrops = std::vector<ItemID>;

    LootTable mainLootTable = {
        {"smc64\\coin\\coin", {0.5f}},
        {"smc64\\coin\\coin_red", {0.2f}},
        {"smc64\\coin\\coin_blue", {0.1f}},
        {"smc64\\powder_keg\\powder_keg", {0.05f}}
    };

    void getLootTable(LootEvent& event, LootTable& lootTableOut) {
        auto entity = Engine::getEntityPointer(event.victimHandle);
        if (!entity) return;
        
        if (entity->resourcePathStartsWith("characters\\flood_infection\\flood_infection"))
            return;

        if (entity->resourcePathStartsWith("characters\\grunt\\grunt")) {
            lootTableOut = {
                {"smc64\\coin\\coin", {1.0f}}
            };
            return;
        }

        lootTableOut = mainLootTable;
    }

    const char* sampleLootTable(LootTable& lootTable) {
        if (lootTable.empty())
            return nullptr;
        float totalWeight = 0.0f;
        for (const auto& pair : lootTable) {
            totalWeight += pair.second.weight;
        }
        float r = Math::uniform(0.0f, totalWeight);
        float cumulativeWeight = 0.0f;
        for (const auto& pair : lootTable) {
            cumulativeWeight += pair.second.weight;
            if (r < cumulativeWeight) {
                return pair.first;
            }
        }
        return nullptr;
    }

    const char* randomLoot(LootEvent& event) {
        LootTable lootTable;
        getLootTable(event, lootTable);
        return sampleLootTable(lootTable);
    }

    const LootDrops generateLoot(LootEvent& event) {
        LootDrops drops;
        drops.push_back(randomLoot(event));
        return drops;
    }

    void dropLootItem(ItemID item, LootEvent& event) {
        if (!item) return;

        auto entity = Engine::getEntityPointer(event.victimHandle);
        if (!entity) return;

        const float zOffset = 0.5f;
        const float zVelocity = 0.05f;
        const float velocityScale = 0.05f;
        Vec3 spawnPos = entity->pos + Vec3{0.0f, 0.0f, zOffset};
        auto handle = spawnEquipment(item, spawnPos);
        auto spawned = Engine::getEntityPointer(handle);
        if (spawned) {
            Vec3 boost = Vec3::randomGaussian(0.5f);
            boost.z = std::abs(boost.z);
            spawned->vel = (boost + event.event->hitDirection) * velocityScale;
            spawned->vel.z = zVelocity;
        }
    }

    void dropLoot(LootEvent& event) {
        LootDrops drops = generateLoot(event);
        for (auto& item : drops) {
            dropLootItem(item, event);
        }
    }

}
