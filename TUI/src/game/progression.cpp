#include "genesis/game/progression.hpp"

namespace genesis::game {

std::string_view skill_name(Skill skill) noexcept
{
    switch (skill) {
    case Skill::Woodcutting: return "Woodcutting";
    case Skill::Mining: return "Mining";
    case Skill::Herbalism: return "Herbalism";
    case Skill::Crafting: return "Crafting";
    case Skill::Count: return {};
    }
    return {};
}

std::string_view slot_name(ToolSlot slot) noexcept
{
    switch (slot) {
    case ToolSlot::Axe: return "Axe";
    case ToolSlot::Pick: return "Pick";
    case ToolSlot::Field: return "Field gear";
    case ToolSlot::Count: return {};
    }
    return {};
}

int skill_rank(int xp) noexcept
{
    if (xp >= maximum_xp) return 4;
    if (xp >= 12) return 3;
    if (xp >= 6) return 2;
    return 1;
}

Skill gathering_skill(ResourceCategory category) noexcept
{
    if (category == ResourceCategory::Tree) return Skill::Woodcutting;
    if (category == ResourceCategory::Rock) return Skill::Mining;
    return Skill::Herbalism;
}

ItemUse item_use(ItemId item) noexcept
{
    switch (item) {
    case ItemId::StoneHatchet: return {"+1 wood per tree harvest.", ToolSlot::Axe};
    case ItemId::ReinforcedHatchet: return {"+2 wood per tree harvest.", ToolSlot::Axe};
    case ItemId::IronHatchet: return {"+3 wood per tree harvest.", ToolSlot::Axe};
    case ItemId::StonePickaxe: return {"+1 mineral; can mine Moonstone and Iron in Stonefall.", ToolSlot::Pick};
    case ItemId::IronPickaxe: return {"+2 minerals; can mine Moonstone and Iron.", ToolSlot::Pick};
    case ItemId::StoneMarker: return {"+2 Limestone per deposit.", ToolSlot::Pick};
    case ItemId::WoodenStaff: return {"+1 from berry bushes and herbs.", ToolSlot::Field};
    case ItemId::HerbSachet: return {"+2 from herbs.", ToolSlot::Field};
    case ItemId::WoodenBowl: return {"+2 from berry bushes.", ToolSlot::Field};
    case ItemId::WayfinderLantern: return {"Lights the Ruins gate and adds +2 Silverleaf.", ToolSlot::Field};
    case ItemId::CarvedTalisman: return {"+1 from every resource, alongside other tools.", ToolSlot::Field};
    case ItemId::LinenCloak: return {"+1 from herbs and berries.", ToolSlot::Field};
    case ItemId::TrailRation: return {"+1 yield for the next 2 gathers.", ToolSlot::Count, 2};
    case ItemId::HerbalPoultice: return {"+1 yield for the next 3 gathers.", ToolSlot::Count, 3};
    case ItemId::HerbalRation: return {"+1 yield for the next 4 gathers.", ToolSlot::Count, 4};
    case ItemId::ChamomileTea: return {"+1 yield for the next 2 gathers.", ToolSlot::Count, 2};
    case ItemId::HealingSalve: return {"+1 yield for the next 3 gathers.", ToolSlot::Count, 3};
    case ItemId::LavenderOil: return {"+1 yield for the next 4 gathers.", ToolSlot::Count, 4};
    case ItemId::ScentedCandle: return {"+1 yield for the next 4 gathers.", ToolSlot::Count, 4};
    default: return {"Material for crafting, trading and experiments."};
    }
}

int tool_yield_bonus(ItemId item, ResourceSpecies species) noexcept
{
    const auto* definition = resource_definition(species);
    if (!definition) return 0;
    const auto category = definition->category;
    switch (item) {
    case ItemId::StoneHatchet: return category == ResourceCategory::Tree ? 1 : 0;
    case ItemId::ReinforcedHatchet: return category == ResourceCategory::Tree ? 2 : 0;
    case ItemId::IronHatchet: return category == ResourceCategory::Tree ? 3 : 0;
    case ItemId::StonePickaxe: return category == ResourceCategory::Rock ? 1 : 0;
    case ItemId::IronPickaxe: return category == ResourceCategory::Rock ? 2 : 0;
    case ItemId::StoneMarker: return species == ResourceSpecies::Limestone ? 2 : 0;
    case ItemId::WoodenStaff: return category == ResourceCategory::Herb || category == ResourceCategory::BerryPlant ? 1 : 0;
    case ItemId::HerbSachet: return category == ResourceCategory::Herb ? 2 : 0;
    case ItemId::WoodenBowl: return category == ResourceCategory::BerryPlant ? 2 : 0;
    case ItemId::WayfinderLantern: return species == ResourceSpecies::Silverleaf ? 2 : 0;
    case ItemId::CarvedTalisman: return 1;
    case ItemId::LinenCloak:
        return category == ResourceCategory::Herb || category == ResourceCategory::BerryPlant ? 1 : 0;
    default: return 0;
    }
}

} // namespace genesis::game
