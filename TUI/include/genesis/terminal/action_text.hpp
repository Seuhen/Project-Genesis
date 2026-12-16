#ifndef GENESIS_TERMINAL_ACTION_TEXT_HPP
#define GENESIS_TERMINAL_ACTION_TEXT_HPP

#include "genesis/game/game.hpp"

#include <string>
#include <string_view>

namespace genesis::terminal {

inline std::string_view direction_name(game::Direction direction)
{
    switch (direction) {
    case game::Direction::North: return "north";
    case game::Direction::West: return "west";
    case game::Direction::South: return "south";
    case game::Direction::East: return "east";
    }
    return "unknown";
}

inline std::string_view movement_message(game::MoveResult result)
{
    switch (result) {
    case game::MoveResult::Moved: return "Moved.";
    case game::MoveResult::OutsideMap: return "You cannot leave the map.";
    case game::MoveResult::BlockedTerrain: return "That terrain is impassable.";
    case game::MoveResult::LockedPassage: return "Speak to Elin and equip the Wayfinder Lantern to open the arch.";
    case game::MoveResult::InvalidDirection: return "Invalid movement direction.";
    case game::MoveResult::EventQueueFull: return "Movement deferred: the event queue is full.";
    case game::MoveResult::TurnLimitReached: return "The turn limit has been reached.";
    }
    return "Unknown movement result.";
}

inline std::string gathering_message(game::GatherResult result)
{
    switch (result.status) {
    case game::GatherStatus::Gathered: {
        std::string message = "Gathered ";
        message += game::item_name(game::resource_definition(result.species)->item);
        message += " x" + std::to_string(result.quantity) + ".";
        if (result.skill_improved) {
            message += " ";
            message += game::skill_name(game::gathering_skill(game::resource_definition(result.species)->category));
            message += " rank increased!";
        }
        return message;
    }
    case game::GatherStatus::NoAdjacentResource: return "No orthogonally adjacent resource to gather.";
    case game::GatherStatus::OutOfRange: return "Out of range. Stand beside the resource.";
    case game::GatherStatus::Depleted: return "All adjacent resources are depleted.";
    case game::GatherStatus::ToolRequired: return "Equip a Stone or Iron Pickaxe to mine Moonstone or Iron Ore.";
    case game::GatherStatus::InventoryLimit: return "The inventory quantity limit would be exceeded.";
    case game::GatherStatus::InventoryAllocationFailed: return "Could not allocate a new inventory entry.";
    case game::GatherStatus::EventQueueFull: return "Cannot gather: the event queue is full.";
    case game::GatherStatus::TurnLimitReached: return "Cannot gather: regeneration would exceed the turn limit.";
    }
    return "Unknown gathering result.";
}

inline std::string_view waiting_message(game::WaitResult result)
{
    switch (result) {
    case game::WaitResult::Waited: return "Waited one turn.";
    case game::WaitResult::EventQueueFull: return "Cannot wait: the event queue is full.";
    case game::WaitResult::TurnLimitReached: return "The turn limit has been reached.";
    }
    return "Unknown wait result.";
}

inline std::string crafting_message(game::CraftResult result)
{
    switch (result.status) {
    case game::CraftStatus::Crafted: {
        std::string message = "Crafted ";
        message += game::item_name(result.output.item);
        message += " x" + std::to_string(result.output.quantity) + ".";
        if (result.discovered) {
            message += " Recipe discovered!";
        }
        if (result.skill_improved) {
            message += " Crafting rank increased!";
        }
        return message;
    }
    case game::CraftStatus::UnknownRecipe: return "That recipe is not in your journal.";
    case game::CraftStatus::NoMatchingRecipe: return "No recipe matches that combination. Materials kept.";
    case game::CraftStatus::InvalidRecipe: return "The recipe amounts are invalid.";
    case game::CraftStatus::InsufficientMaterials: return "You do not have enough of the selected materials.";
    case game::CraftStatus::OutputOverflow: return "The output would exceed the inventory quantity limit.";
    case game::CraftStatus::AllocationFailed: return "Could not allocate an output stack. Materials kept.";
    case game::CraftStatus::EventQueueFull: return "Cannot craft: the event queue is full.";
    case game::CraftStatus::TurnLimitReached: return "The turn limit has been reached.";
    }
    return "Unknown crafting result.";
}

inline std::string_view use_message(game::UseResult result)
{
    switch (result) {
    case game::UseResult::Equipped: return "Equipped.";
    case game::UseResult::Unequipped: return "Unequipped.";
    case game::UseResult::Consumed: return "Supply used. Your next gathers yield more.";
    case game::UseResult::NotOwned: return "You don't own that item.";
    case game::UseResult::NotUsable: return "This item is a crafting material.";
    case game::UseResult::BoostActive: return "Finish your current supply bonus first.";
    }
    return "Unknown item action.";
}

inline std::string trade_message(game::TradeResult result)
{
    switch (result.status) {
    case game::TradeStatus::Ok:
        return (result.recipe_purchase ? "Learned " : "Traded ")
            + std::string(game::item_name(result.item)) + (result.recipe_purchase ? "." : " x"
            + std::to_string(result.quantity) + ". Coins: " + std::to_string(result.coins));
    case game::TradeStatus::InvalidMerchant: return "No merchant is available here.";
    case game::TradeStatus::InvalidOffer: return "That offer is no longer available.";
    case game::TradeStatus::InvalidQuantity: return "Choose a positive quantity (recipes and the seal are one each).";
    case game::TradeStatus::SoldOut: return "That offer is sold out.";
    case game::TradeStatus::AlreadyKnown: return "You already know that recipe.";
    case game::TradeStatus::InsufficientFunds: return "You cannot afford that.";
    case game::TradeStatus::InsufficientItems: return "You do not have enough of that item.";
    case game::TradeStatus::Equipped: return "Unequip that tool before selling it.";
    case game::TradeStatus::NotSellable: return "That item cannot be sold.";
    case game::TradeStatus::InventoryLimit: return "The inventory quantity limit would be exceeded.";
    case game::TradeStatus::AllocationFailed: return "Could not allocate an inventory entry.";
    case game::TradeStatus::CoinLimit: return "The coin balance limit would be exceeded.";
    }
    return "Unknown trade result.";
}

inline std::string contract_message(game::ContractResult result)
{
    switch (result.status) {
    case game::ContractStatus::Fulfilled:
        return "Contract fulfilled. Earned " + std::to_string(result.reward)
            + " coins. Coins: " + std::to_string(result.coins);
    case game::ContractStatus::InvalidContract: return "That contract does not exist.";
    case game::ContractStatus::AlreadyCompleted: return "That contract is already complete.";
    case game::ContractStatus::InsufficientItems: return "You do not have the goods for that contract.";
    case game::ContractStatus::CoinLimit: return "The coin balance limit would be exceeded.";
    }
    return "Unknown contract result.";
}

} // namespace genesis::terminal

#endif
