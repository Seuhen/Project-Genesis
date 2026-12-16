#include "genesis/game/recipe_registry.hpp"

#include <new>
#include <stdexcept>

namespace genesis::game {
namespace {

constexpr RecipeEntry academic_recipes[] = {
    {
        {RecipeId::HerbSachet, {{{ItemId::Lavender, 1}, {ItemId::Chamomile, 1}}, 2}, {ItemId::HerbSachet, 1},
         "Herb pouch: one of each garden flower."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::TrailRation, {{{ItemId::Berries, 2}}, 1}, {ItemId::TrailRation, 1}},
        RecipeKnowledge::Known
    },
    {
        {RecipeId::StoneMarker, {{{ItemId::Granite, 1}, {ItemId::Limestone, 1}}, 2}, {ItemId::StoneMarker, 1}},
        RecipeKnowledge::Known
    },
    {
        {RecipeId::StoneHatchet, {{{ItemId::PineWood, 2}, {ItemId::Granite, 1}}, 2}, {ItemId::StoneHatchet, 1}},
        RecipeKnowledge::Known
    },
    {
        {RecipeId::WoodenStaff, {{{ItemId::OakWood, 2}}, 1}, {ItemId::WoodenStaff, 1}},
        RecipeKnowledge::Known
    },
    {
        {RecipeId::HerbalPoultice, {{{ItemId::Chamomile, 2}, {ItemId::Berries, 1}}, 2}, {ItemId::HerbalPoultice, 1},
         "Field remedy: two white flowers + one berry."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::ReinforcedHatchet, {{{ItemId::MahoganyWood, 2}, {ItemId::Granite, 2}}, 2}, {ItemId::ReinforcedHatchet, 1},
         "Stronger axe: two red timbers + two gray stones."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::WoodenBowl, {{{ItemId::PineWood, 2}}, 1}, {ItemId::WoodenBowl, 1},
         "Berry bowl: two timbers from the pointed tree."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::CarvedTalisman, {{{ItemId::MahoganyWood, 1}, {ItemId::Limestone, 1}}, 2}, {ItemId::CarvedTalisman, 1},
         "Explorer's charm: one red timber + one pale stone."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::HerbalRation, {{{ItemId::TrailRation, 1}, {ItemId::Chamomile, 1}}, 2}, {ItemId::HerbalRation, 1},
         "Long-lasting meal: ration + one white flower."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::StonePickaxe, {{{ItemId::OakWood, 2}, {ItemId::Granite, 2}}, 2}, {ItemId::StonePickaxe, 1}},
        RecipeKnowledge::Known
    },
    {
        {RecipeId::WayfinderLantern, {{{ItemId::MahoganyWood, 1}, {ItemId::Moonstone, 1}, {ItemId::Silverleaf, 1}}, 3},
         {ItemId::WayfinderLantern, 1}, "Wayfinder: 1 red timber + 1 moonstone + 1 silverleaf."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::IronIngot, {{{ItemId::IronOre, 2}, {ItemId::Charcoal, 1}}, 2}, {ItemId::IronIngot, 1},
         "Smelt iron: two dark ore + one charcoal."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::Charcoal, {{{ItemId::Wood, 2}, {ItemId::Stone, 2}}, 2}, {ItemId::Charcoal, 1}},
        RecipeKnowledge::Known
    },
    {
        {RecipeId::Dye, {{{ItemId::Berries, 2}, {ItemId::Lavender, 1}}, 2}, {ItemId::Dye, 1},
         "Crush berries and lavender into a lasting dye."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::OakChair, {{{ItemId::OakWood, 3}, {ItemId::Linen, 1}}, 2}, {ItemId::OakChair, 1},
         "A sturdy chair: three oak lengths and one linen pad."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::PineShelf, {{{ItemId::PineWood, 3}, {ItemId::Granite, 2}}, 2}, {ItemId::PineShelf, 1},
         "A wall shelf: three pine boards braced with granite."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::MahoganyChest, {{{ItemId::MahoganyWood, 4}, {ItemId::IronIngot, 2}}, 2}, {ItemId::MahoganyChest, 1},
         "A merchant's chest: four red boards and two iron fittings."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::WoodenToy, {{{ItemId::PineWood, 1}, {ItemId::Dye, 1}}, 2}, {ItemId::WoodenToy, 1},
         "A painted toy carved from a single pine block."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::Barrel, {{{ItemId::OakWood, 4}, {ItemId::IronIngot, 2}}, 2}, {ItemId::Barrel, 1},
         "A trade barrel: four oak staves and two iron hoops."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::GraniteStatue, {{{ItemId::Granite, 4}, {ItemId::Limestone, 1}}, 2}, {ItemId::GraniteStatue, 1},
         "A carved figure: four granite blocks finished with limestone."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::StoneLamp, {{{ItemId::Granite, 2}, {ItemId::Glass, 1}, {ItemId::Charcoal, 1}}, 3}, {ItemId::StoneLamp, 1},
         "A steady lamp: granite base, glass pane and charcoal fuel."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::Whetstone, {{{ItemId::Granite, 2}, {ItemId::Limestone, 1}}, 2}, {ItemId::Whetstone, 1},
         "A sharpening stone of granite and limestone."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::Chisel, {{{ItemId::IronIngot, 1}, {ItemId::OakWood, 1}}, 2}, {ItemId::Chisel, 1},
         "A mason's chisel: one iron ingot on an oak handle."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::LavenderOil, {{{ItemId::Lavender, 3}, {ItemId::Glass, 1}}, 2}, {ItemId::LavenderOil, 1},
         "Pressed lavender in a small glass flask."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::ChamomileTea, {{{ItemId::Chamomile, 3}, {ItemId::Berries, 1}}, 2}, {ItemId::ChamomileTea, 1},
         "A calming tea: three white flowers and one berry."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::HealingSalve, {{{ItemId::Chamomile, 2}, {ItemId::Lavender, 1}, {ItemId::Berries, 1}}, 3}, {ItemId::HealingSalve, 1},
         "A field salve of chamomile, lavender and berries."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::ScentedCandle, {{{ItemId::Lavender, 1}, {ItemId::Charcoal, 1}, {ItemId::Linen, 1}}, 3}, {ItemId::ScentedCandle, 1},
         "A lavender candle: flower, charcoal and a linen wick."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::LinenCloak, {{{ItemId::Linen, 3}, {ItemId::Dye, 1}}, 2}, {ItemId::LinenCloak, 1},
         "A dyed cloak of three linen lengths."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::GlassVase, {{{ItemId::Glass, 2}, {ItemId::Silverleaf, 1}}, 2}, {ItemId::GlassVase, 1},
         "A silver-veined vase of two glass panes."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::IronHatchet, {{{ItemId::IronIngot, 2}, {ItemId::OakWood, 2}}, 2}, {ItemId::IronHatchet, 1},
         "A master axe: two iron ingots on two oak hafts."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::IronPickaxe, {{{ItemId::IronIngot, 2}, {ItemId::PineWood, 2}}, 2}, {ItemId::IronPickaxe, 1},
         "A master pick: two iron ingots on two pine hafts."},
        RecipeKnowledge::Undiscovered
    },
    {
        {RecipeId::MoonstonePendant, {{{ItemId::Moonstone, 1}, {ItemId::Silverleaf, 1}, {ItemId::Linen, 1}}, 3}, {ItemId::MoonstonePendant, 1},
         "A moonstone pendant threaded with silverleaf."},
        RecipeKnowledge::Undiscovered
    },
};

static_assert(sizeof(academic_recipes) / sizeof(*academic_recipes) <= RecipeRegistry::capacity);

} // namespace

bool operator==(const IngredientList& first, const IngredientList& second) noexcept
{
    if (first.count != second.count || first.count > IngredientList::capacity) {
        return false;
    }
    for (std::size_t index = 0; index < first.count; ++index) {
        if (first.entries[index].item != second.entries[index].item
            || first.entries[index].quantity != second.entries[index].quantity) {
            return false;
        }
    }
    return true;
}

std::size_t IngredientHash::operator()(const IngredientList& key) const noexcept
{
    if (key.count > IngredientList::capacity) {
        return 0;
    }
    std::size_t hash = key.count;
    for (std::size_t index = 0; index < key.count; ++index) {
        hash = hash * 31 + static_cast<std::size_t>(key.entries[index].item);
        hash = hash * 31 + static_cast<std::size_t>(key.entries[index].quantity);
    }
    return hash;
}

RecipeRegistry::RecipeRegistry(RecipeCatalogue catalogue)
{
    if (catalogue != RecipeCatalogue::Empty) {
        for (const auto& recipe : academic_recipes) {
            if (catalogue == RecipeCatalogue::Academic
                && (recipe.definition.id == RecipeId::WayfinderLantern
                    || recipe.definition.id >= RecipeId::IronIngot)) continue;
            const auto result = register_recipe(recipe.definition, recipe.initial_knowledge);
            if (result == RegistrationResult::AllocationFailed) {
                throw std::bad_alloc{};
            }
            if (result != RegistrationResult::Added) {
                throw std::logic_error("Invalid Academic Edition recipe catalogue");
            }
        }
    }
}

RegistrationResult RecipeRegistry::register_recipe(const RecipeDefinition& recipe, RecipeKnowledge knowledge) noexcept
{
    IngredientList canonical;
    if (recipe.id == RecipeId::Invalid || recipe.output.quantity <= 0 || item_name(recipe.output.item).empty()
        || (knowledge != RecipeKnowledge::Known && knowledge != RecipeKnowledge::Undiscovered)
        || !canonicalize_ingredients(recipe.ingredients, canonical)) {
        return RegistrationResult::InvalidRecipe;
    }

    try {
        if (!by_id_.insert(recipe.id, {{recipe.id, canonical, recipe.output, recipe.clue}, knowledge})) {
            return RegistrationResult::DuplicateId;
        }
    } catch (const std::bad_alloc&) {
        return RegistrationResult::AllocationFailed;
    }

    // The fixed hash index stores only copied ingredients and IDs; it cannot allocate.
    const auto indexed = by_ingredients_.insert(canonical, recipe.id);
    if (indexed == dsa::HashInsertResult::Inserted) {
        return RegistrationResult::Added;
    }

    // A rejected index insertion leaves the hash unchanged. Remove only our new tree node.
    by_id_.erase(recipe.id);
    return indexed == dsa::HashInsertResult::DuplicateKey
        ? RegistrationResult::DuplicateIngredients : RegistrationResult::Full;
}

const RecipeEntry* RecipeRegistry::find_by_id(RecipeId id) const noexcept
{
    return by_id_.find(id);
}

const RecipeEntry* RecipeRegistry::find_by_ingredients(const IngredientList& ingredients) const noexcept
{
    IngredientList canonical;
    if (!canonicalize_ingredients(ingredients, canonical)) {
        return nullptr;
    }
    const RecipeId* id = by_ingredients_.find(canonical);
    return id ? find_by_id(*id) : nullptr;
}

std::size_t RecipeRegistry::size() const noexcept
{
    return by_id_.size();
}

bool RecipeRegistry::empty() const noexcept
{
    return by_id_.empty();
}

} // namespace genesis::game
