#include "genesis/game/game.hpp"

#include <limits>

namespace genesis::game {

bool Game::knows_recipe(const RecipeEntry& recipe) const noexcept
{
    if (recipe.initial_knowledge == RecipeKnowledge::Known) {
        return true;
    }
    for (std::size_t index = 0; index < discovery_count_; ++index) {
        if (discoveries_[index] == recipe.definition.id) {
            return true;
        }
    }
    return false;
}

const RecipeDefinition* Game::known_recipe(RecipeId id) const noexcept
{
    const auto* recipe = recipes_.find_by_id(id);
    return recipe && knows_recipe(*recipe) ? &recipe->definition : nullptr;
}

CraftResult Game::craft_known(RecipeId id) noexcept
{
    const auto* recipe = recipes_.find_by_id(id);
    if (!recipe || !knows_recipe(*recipe)) {
        return {CraftStatus::UnknownRecipe};
    }
    return apply_recipe(*recipe);
}

CraftResult Game::experiment(const IngredientList& ingredients) noexcept
{
    // Invalid combinations and valid misses both reveal nothing about hidden recipes.
    const auto* recipe = recipes_.find_by_ingredients(ingredients);
    return recipe ? apply_recipe(*recipe) : CraftResult{CraftStatus::NoMatchingRecipe};
}

CraftResult Game::apply_recipe(const RecipeEntry& recipe) noexcept
{
    if (turn_ == std::numeric_limits<Turn>::max()) {
        return {CraftStatus::TurnLimitReached};
    }
    if (!events_.has_room(1)) {
        return {CraftStatus::EventQueueFull};
    }

    const auto& definition = recipe.definition;
    const bool discovered = !knows_recipe(recipe);
    switch (inventory_.exchange(definition.ingredients, definition.output)) {
    case ExchangeResult::InvalidAmounts: return {CraftStatus::InvalidRecipe};
    case ExchangeResult::InsufficientItems: return {CraftStatus::InsufficientMaterials};
    case ExchangeResult::OutputOverflow: return {CraftStatus::OutputOverflow};
    case ExchangeResult::AllocationFailed: return {CraftStatus::AllocationFailed};
    case ExchangeResult::Exchanged: break;
    }

    if (discovered) {
        // Only one entry per registered recipe can be learned, so the array fits.
        discoveries_[discovery_count_++] = definition.id;
    }
    for (auto& item : equipment_) {
        if (item != no_tool && !inventory_.find(item)) item = no_tool;
    }
    const bool improved = award_xp(Skill::Crafting);
    finish_turn({turn_ + 1, CraftAction{definition.id, definition.output, discovered}});
    return {CraftStatus::Crafted, definition.output, discovered, improved};
}

} // namespace genesis::game
