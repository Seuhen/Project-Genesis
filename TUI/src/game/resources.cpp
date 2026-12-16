#include "genesis/game/resources.hpp"

#include <cstddef>

namespace genesis::game {
namespace {

// Indexed by ResourceSpecies, starting with Oak. Yields and delays are provisional.
constexpr ResourceDefinition catalogue[] = {
    {ResourceCategory::Tree, "Oak", ItemId::OakWood, 2, 12},
    {ResourceCategory::Tree, "Pine", ItemId::PineWood, 2, 10},
    {ResourceCategory::Tree, "Mahogany", ItemId::MahoganyWood, 1, 18},
    {ResourceCategory::Rock, "Granite", ItemId::Granite, 2, 15},
    {ResourceCategory::Rock, "Limestone", ItemId::Limestone, 2, 12},
    {ResourceCategory::BerryPlant, "Wild Berries", ItemId::Berries, 3, 6},
    {ResourceCategory::Herb, "Chamomile", ItemId::Chamomile, 1, 8},
    {ResourceCategory::Herb, "Lavender", ItemId::Lavender, 1, 8},
    {ResourceCategory::Rock, "Moonstone Vein", ItemId::Moonstone, 1, 14},
    {ResourceCategory::Herb, "Silverleaf", ItemId::Silverleaf, 1, 10},
    {ResourceCategory::Rock, "Iron Vein", ItemId::IronOre, 2, 16},
};
static_assert(sizeof(catalogue) / sizeof(*catalogue) == static_cast<std::size_t>(ResourceSpecies::Count) - 1);

} // namespace

const ResourceDefinition* resource_definition(ResourceSpecies species) noexcept
{
    if (species < ResourceSpecies::Oak || species >= ResourceSpecies::Count) {
        return nullptr;
    }
    return &catalogue[static_cast<std::size_t>(species) - 1];
}

} // namespace genesis::game
