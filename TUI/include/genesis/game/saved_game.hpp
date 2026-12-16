#ifndef GENESIS_GAME_SAVED_GAME_HPP
#define GENESIS_GAME_SAVED_GAME_HPP

#include "genesis/game/game.hpp"

namespace genesis::game {

struct SavedGame {
    static constexpr std::size_t item_limit = static_cast<std::size_t>(ItemId::Count);

    Seed seed = 0;
    Mode mode = Mode::Classic;
    AdventureProgress adventure{};
    Turn turn = 0;
    Position player = World::spawn;
    ItemAmount items[item_limit]{};
    std::size_t item_count = 0;
    ItemId gear[tool_slot_count]{no_tool, no_tool, no_tool};
    int xp[skill_count]{};
    int supply_charges = 0;
    RecipeId discoveries[RecipeRegistry::capacity]{};
    std::size_t discovery_count = 0;
    bool economy_present = false;
    int coins = 0;
    int lifetime_earned = 0;
    unsigned completed_contracts = 0;
    unsigned resource_catalogue = 0; // Optional in version 3; absent in older saves.
    int market_stock[merchant_count][merchant_offer_capacity]{};
    RegenerateResource pending[World::adventure_resource_capacity]{};
    std::size_t pending_count = 0;
};

} // namespace genesis::game

#endif
