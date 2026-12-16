#ifndef GENESIS_GAME_RESOURCES_HPP
#define GENESIS_GAME_RESOURCES_HPP

#include "genesis/game/inventory.hpp"

#include <cstdint>
#include <string_view>

namespace genesis::game {

using Turn = std::uint64_t;
using Seed = std::uint32_t;

enum class ResourceCategory { Tree, Rock, BerryPlant, Herb };
enum class ResourceSpecies { None, Oak, Pine, Mahogany, Granite, Limestone, WildBerries, Chamomile, Lavender,
                             Moonstone, Silverleaf, IronOre, Count };
enum class ResourceState { Available, Depleted };

struct ResourceDefinition {
    ResourceCategory category;
    std::string_view name;
    ItemId item;
    int yield;
    Turn regeneration_delay;
};

// Definitions and their names have static lifetime. None and invalid IDs have no definition.
const ResourceDefinition* resource_definition(ResourceSpecies species) noexcept;

struct ResourceNode {
    ResourceSpecies species = ResourceSpecies::None;
    ResourceState state = ResourceState::Available;
    Turn regeneration_turn = 0; // Nonzero only while depleted.
};

} // namespace genesis::game

#endif
