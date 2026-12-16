#ifndef GENESIS_GAME_PROGRESSION_HPP
#define GENESIS_GAME_PROGRESSION_HPP

#include "genesis/game/resources.hpp"

namespace genesis::game {

enum class Skill { Woodcutting, Mining, Herbalism, Crafting, Count };
enum class ToolSlot { Axe, Pick, Field, Count };

inline constexpr int skill_count = static_cast<int>(Skill::Count);
inline constexpr int tool_slot_count = static_cast<int>(ToolSlot::Count);
inline constexpr ItemId no_tool = static_cast<ItemId>(-1);
inline constexpr int maximum_xp = 20;
inline constexpr int maximum_supply_charges = 5;

struct ItemUse {
    std::string_view description;
    ToolSlot slot = ToolSlot::Count;
    int supply_charges = 0;
};

std::string_view skill_name(Skill skill) noexcept;
std::string_view slot_name(ToolSlot slot) noexcept;
int skill_rank(int xp) noexcept;
Skill gathering_skill(ResourceCategory category) noexcept;
ItemUse item_use(ItemId item) noexcept;
int tool_yield_bonus(ItemId item, ResourceSpecies species) noexcept;

} // namespace genesis::game

#endif
