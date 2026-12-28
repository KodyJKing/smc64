#include "Loot.hpp"
#include "engine/halo1.hpp"
#include "math/Math.hpp"
#include <map>

namespace Mod::Mario::Loot {

    struct LootItem {
        float weight;
    };

    std::map<const char*, float> lootTable = {
        {"smc64\\coin\\coin", {0.5f}},
        {"smc64\\coin\\coin_red", {0.3f}},
        {"smc64\\coin\\coin_blue", {0.2f}},
        {"smc64\\powder_keg\\powder_keg", {0.05f}}
    };

    const char* randomLoot(LootEvent& event) {
        float totalWeight = 0.0f;
        for (const auto& pair : lootTable) {
            totalWeight += pair.second;
        }
        // Example loot table logic, can be expanded with more items and probabilities
        float r = Math::uniform(0.0f, totalWeight);
        float cumulativeWeight = 0.0f;
        for (const auto& pair : lootTable) {
            cumulativeWeight += pair.second;
            if (r < cumulativeWeight) {
                return pair.first;
            }
        }
        return nullptr; // Should never reach here if lootTable is not empty
    }

}