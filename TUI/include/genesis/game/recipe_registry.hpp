#ifndef GENESIS_GAME_RECIPE_REGISTRY_HPP
#define GENESIS_GAME_RECIPE_REGISTRY_HPP

#include "genesis/dsa/binary_search_tree.hpp"
#include "genesis/dsa/hash_table.hpp"
#include "genesis/game/inventory.hpp"

#include <cstddef>
#include <cstdint>

namespace genesis::game {

// Nonzero IDs identify recipes independently of their position in the catalogue.
enum class RecipeId : std::uint16_t {
    Invalid = 0, TrailRation = 10, StoneMarker = 20, HerbSachet = 30, StoneHatchet = 40, WoodenStaff = 50,
    HerbalPoultice = 60, ReinforcedHatchet = 70, WoodenBowl = 80, CarvedTalisman = 90, HerbalRation = 100,
    StonePickaxe = 110, WayfinderLantern = 120,
    IronIngot = 130, Charcoal = 140, Dye = 150, OakChair = 160, PineShelf = 170, MahoganyChest = 180,
    WoodenToy = 190, Barrel = 200, GraniteStatue = 210, StoneLamp = 220, Whetstone = 230, Chisel = 240,
    LavenderOil = 250, ChamomileTea = 260, HealingSalve = 270, ScentedCandle = 280, LinenCloak = 290,
    GlassVase = 300, IronHatchet = 310, IronPickaxe = 320, MoonstonePendant = 330
};

// Equality and hashing examine only the active records. The registry indexes
// canonical lists: unique item IDs in ascending order, with positive quantities.
bool operator==(const IngredientList& first, const IngredientList& second) noexcept;

struct IngredientHash {
    std::size_t operator()(const IngredientList& key) const noexcept;
};

struct RecipeDefinition {
    RecipeId id;
    IngredientList ingredients;
    ItemAmount output;
    std::string_view clue{}; // Optional text from a static catalogue string.
};

enum class RecipeKnowledge { Known, Undiscovered };

struct RecipeEntry {
    RecipeDefinition definition;
    RecipeKnowledge initial_knowledge; // Catalogue metadata, separate from the recipe formula.
};

enum class RecipeCatalogue { Empty, Academic, Adventure };
enum class RegistrationResult { Added, InvalidRecipe, DuplicateId, DuplicateIngredients, Full, AllocationFailed };

class RecipeRegistry {
public:
    static constexpr std::size_t capacity = 37;
    // The ingredient lookup is an open-addressing index with its own fixed size.
    static constexpr std::size_t index_capacity = 53;

    explicit RecipeRegistry(RecipeCatalogue catalogue = RecipeCatalogue::Empty);

    RegistrationResult register_recipe(const RecipeDefinition& recipe, RecipeKnowledge knowledge) noexcept;

    // Both lookups borrow the same immutable entry from the registry's tree.
    const RecipeEntry* find_by_id(RecipeId id) const noexcept;
    const RecipeEntry* find_by_ingredients(const IngredientList& ingredients) const noexcept;
    std::size_t size() const noexcept;
    bool empty() const noexcept;

    // The visitor receives const entries and must not register recipes during traversal.
    template <typename Visitor>
    void for_each_in_order(Visitor visit) const
    {
        by_id_.for_each_in_order([&](RecipeId, const RecipeEntry& entry) { visit(entry); });
    }

    template <typename Visitor>
    void visit_tree(Visitor visit) const { by_id_.for_each_link(visit); }

    template <typename Visitor>
    void visit_slots(Visitor visit) const { by_ingredients_.for_each_slot(visit); }

private:
    dsa::BinarySearchTree<RecipeId, RecipeEntry> by_id_;
    dsa::HashTable<IngredientList, RecipeId, index_capacity, IngredientHash> by_ingredients_;
};

} // namespace genesis::game

#endif
