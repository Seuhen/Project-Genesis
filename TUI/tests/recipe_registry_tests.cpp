#include "genesis/game/recipe_registry.hpp"
#include "test_support.hpp"

#include <cstddef>
#include <limits>
#include <type_traits>

namespace {

using genesis::game::IngredientHash;
using genesis::game::IngredientList;
using genesis::game::ItemId;
using genesis::game::RecipeCatalogue;
using genesis::game::RecipeDefinition;
using genesis::game::RecipeEntry;
using genesis::game::RecipeId;
using genesis::game::RecipeKnowledge;
using genesis::game::RecipeRegistry;
using genesis::game::RegistrationResult;
using genesis::test::TestChecks;

IngredientList bread(int quantity)
{
    return {{{ItemId::Bread, quantity}}, 1};
}

void test_canonical_lookup(TestChecks& checks)
{
    RecipeRegistry registry;
    checks.expect(registry.empty() && registry.size() == 0, "the default registry is empty");
    const RecipeDefinition recipe{
        RecipeId::TrailRation, {{{ItemId::Berries, 1}, {ItemId::Bread, 1}, {ItemId::Berries, 2}}, 3},
        {ItemId::TrailRation, 2}
    };
    checks.expect(registry.register_recipe(recipe, RecipeKnowledge::Known) == RegistrationResult::Added,
                  "register a recipe with unordered repeated items");
    const auto& view = registry;
    static_assert(std::is_same_v<decltype(view.find_by_id(RecipeId::TrailRation)), const RecipeEntry*>);
    const auto* entry = view.find_by_id(RecipeId::TrailRation);
    checks.expect(entry && entry->definition.id == RecipeId::TrailRation
                      && entry->definition.output.item == ItemId::TrailRation
                      && entry->definition.output.quantity == 2
                      && entry->initial_knowledge == RecipeKnowledge::Known, "ID lookup returns the stored definition");
    const IngredientList combined{{{ItemId::Bread, 1}, {ItemId::Berries, 3}}, 2};
    checks.expect(entry && entry->definition.ingredients == combined,
                  "the definition is stored with sorted and merged ingredients");
    checks.expect(entry && view.find_by_ingredients(combined) == entry
                      && view.find_by_ingredients(recipe.ingredients) == entry,
                  "both lookup indexes return the same object, including repeated-ingredient inputs");
    const IngredientList reversed{{{ItemId::Berries, 3}, {ItemId::Bread, 1}}, 2};
    const IngredientList different_quantity{{{ItemId::Bread, 1}, {ItemId::Berries, 2}}, 2};
    checks.expect(entry && view.find_by_ingredients(reversed) == entry, "order does not change recipe identity");
    checks.expect(!view.find_by_ingredients(different_quantity) && !view.find_by_ingredients(bread(1)),
                  "quantity changes and missing ingredients are not matches");
    checks.expect(!view.find_by_id(RecipeId::StoneMarker) && view.size() == 1, "unknown IDs are absent");
}

void test_duplicate_registration(TestChecks& checks)
{
    RecipeRegistry registry;
    const RecipeDefinition original{RecipeId::TrailRation, bread(2), {ItemId::TrailRation, 1}};
    checks.expect(registry.register_recipe(original, RecipeKnowledge::Known) == RegistrationResult::Added,
                  "add a recipe before checking rejected registrations");
    const auto* retained = registry.find_by_id(original.id);
    const RecipeDefinition same_id{original.id, bread(3), {ItemId::HerbSachet, 1}};
    checks.expect(registry.register_recipe(same_id, RecipeKnowledge::Undiscovered) == RegistrationResult::DuplicateId,
                  "reject a reused ID with different ingredients");
    checks.expect(!registry.find_by_ingredients(same_id.ingredients), "a duplicate ID leaves no ingredient index entry");

    const IngredientList repeated{{{ItemId::Bread, 1}, {ItemId::Bread, 1}}, 2};
    const RecipeDefinition same_ingredients{RecipeId::HerbSachet, repeated, {ItemId::HerbSachet, 1}};
    checks.expect(registry.register_recipe(same_ingredients, RecipeKnowledge::Undiscovered)
                      == RegistrationResult::DuplicateIngredients, "reject a canonical combination assigned to another ID");
    checks.expect(!registry.find_by_id(same_ingredients.id), "a duplicate ingredient key rolls back the new BST node");
    checks.expect(retained && registry.size() == 1 && registry.find_by_id(original.id) == retained
                      && registry.find_by_ingredients(repeated) == retained
                      && retained->initial_knowledge == RecipeKnowledge::Known,
                  "both failures preserve the original definition and knowledge metadata");
    checks.expect(registry.register_recipe({same_ingredients.id, bread(3), same_ingredients.output},
                                           RecipeKnowledge::Undiscovered) == RegistrationResult::Added,
                  "both the rolled-back ID and previously unused ingredients remain reusable");
}

void test_validation(TestChecks& checks)
{
    RecipeRegistry registry;
    IngredientList too_many;
    too_many.count = IngredientList::capacity + 1;
    const int limit = std::numeric_limits<int>::max();
    const IngredientList invalid[] = {
        {}, too_many, bread(0), bread(-1), {{{static_cast<ItemId>(-1), 1}}, 1},
        {{{ItemId::Bread, 1}, {ItemId::Bread, limit}}, 2}
    };
    for (const auto& list : invalid) {
        checks.expect(registry.register_recipe({RecipeId::TrailRation, list, {ItemId::TrailRation, 1}},
                                               RecipeKnowledge::Known) == RegistrationResult::InvalidRecipe,
                      "reject empty, oversized, invalid item, nonpositive, and overflowing ingredients");
        checks.expect(!registry.find_by_ingredients(list) && registry.empty(), "invalid ingredients leave no record");
    }
    checks.expect(registry.register_recipe({RecipeId::Invalid, bread(1), {ItemId::TrailRation, 1}},
                                           RecipeKnowledge::Known) == RegistrationResult::InvalidRecipe,
                  "zero is not a stable recipe ID");
    checks.expect(registry.register_recipe({RecipeId::TrailRation, bread(1), {ItemId::TrailRation, 0}},
                                           RecipeKnowledge::Known) == RegistrationResult::InvalidRecipe,
                  "zero output quantities are invalid");
    checks.expect(registry.register_recipe({RecipeId::TrailRation, bread(1), {static_cast<ItemId>(-1), 1}},
                                           RecipeKnowledge::Known) == RegistrationResult::InvalidRecipe,
                  "unknown output items are invalid");
    checks.expect(registry.register_recipe({RecipeId::TrailRation, bread(1), {ItemId::TrailRation, 1}},
                                           static_cast<RecipeKnowledge>(99)) == RegistrationResult::InvalidRecipe,
                  "unknown knowledge metadata is invalid");
    checks.expect(registry.empty() && !registry.find_by_id(RecipeId::TrailRation), "validation precedes either index");
    const IngredientList maximum{{{ItemId::Bread, limit - 1}, {ItemId::Bread, 1}}, 2};
    checks.expect(registry.register_recipe({RecipeId::TrailRation, maximum, {ItemId::TrailRation, 1}},
                                           RecipeKnowledge::Known) == RegistrationResult::Added,
                  "a combined quantity equal to the maximum integer is accepted");
    const auto* entry = registry.find_by_ingredients(bread(limit));
    checks.expect(entry && entry->definition.ingredients.entries[0].quantity == limit,
                  "the largest valid quantity is preserved");
}

void test_hash_collision(TestChecks& checks)
{
    const auto difference = static_cast<int>(RecipeRegistry::index_capacity);
    const auto first = bread(1);
    const auto second = bread(1 + difference);
    const auto missing = bread(1 + 2 * difference);
    const IngredientHash hash;
    const auto first_bucket = hash(first) % RecipeRegistry::index_capacity;
    checks.expect(hash(second) % RecipeRegistry::index_capacity == first_bucket
                      && hash(missing) % RecipeRegistry::index_capacity == first_bucket,
                  "distinct quantities deliberately collide in the registry");
    RecipeRegistry registry;
    checks.expect(registry.register_recipe({RecipeId::TrailRation, first, {ItemId::TrailRation, 1}},
                                           RecipeKnowledge::Known) == RegistrationResult::Added
                      && registry.register_recipe({RecipeId::HerbSachet, second, {ItemId::HerbSachet, 1}},
                                                   RecipeKnowledge::Undiscovered) == RegistrationResult::Added,
                  "colliding but unequal recipes can both be registered");
    const auto* first_entry = registry.find_by_id(RecipeId::TrailRation);
    const auto* second_entry = registry.find_by_id(RecipeId::HerbSachet);
    checks.expect(first_entry && second_entry && first_entry != second_entry
                      && registry.find_by_ingredients(first) == first_entry
                      && registry.find_by_ingredients(second) == second_entry
                      && !registry.find_by_ingredients(missing),
                  "only the complete key is a match, never just the bucket");
}

void test_full_rollback(TestChecks& checks)
{
    RecipeRegistry registry;
    for (std::size_t index = 0; index < RecipeRegistry::index_capacity; ++index) {
        const auto id = static_cast<RecipeId>(100 + index);
        checks.expect(registry.register_recipe({id, bread(static_cast<int>(index + 1)), {ItemId::TrailRation, 1}},
                                               RecipeKnowledge::Known) == RegistrationResult::Added,
                      "fill the bounded recipe index");
    }
    const auto* retained = registry.find_by_id(static_cast<RecipeId>(100));
    const RecipeDefinition excess{RecipeId::TrailRation, bread(100), {ItemId::TrailRation, 1}};
    checks.expect(registry.register_recipe(excess, RecipeKnowledge::Known) == RegistrationResult::Full,
                  "a new ingredient combination is rejected when the hash index is full");
    checks.expect(registry.size() == RecipeRegistry::index_capacity && !registry.find_by_id(excess.id)
                      && !registry.find_by_ingredients(excess.ingredients), "full-index failure leaves neither orphan");
    checks.expect(retained && registry.find_by_ingredients(bread(1)) == retained,
                  "rollback keeps existing borrowed records reachable");
    for (std::size_t index = 0; index < RecipeRegistry::index_capacity; ++index) {
        const auto* id_match = registry.find_by_id(static_cast<RecipeId>(100 + index));
        checks.expect(id_match && registry.find_by_ingredients(bread(static_cast<int>(index + 1))) == id_match,
                      "every existing entry remains indexed by both keys after rollback");
    }
}

void test_academic_catalogue(TestChecks& checks)
{
    const RecipeRegistry registry(RecipeCatalogue::Academic);
    struct RecipeCheck {
        RecipeId id;
        ItemId output;
        RecipeKnowledge knowledge;
        IngredientList ingredients;
    };
    constexpr auto known = RecipeKnowledge::Known;
    constexpr auto hidden = RecipeKnowledge::Undiscovered;
    const RecipeCheck expected[] = {
        {RecipeId::TrailRation, ItemId::TrailRation, known, {{{ItemId::Berries, 2}}, 1}},
        {RecipeId::StoneMarker, ItemId::StoneMarker, known, {{{ItemId::Granite, 1}, {ItemId::Limestone, 1}}, 2}},
        {RecipeId::HerbSachet, ItemId::HerbSachet, hidden, {{{ItemId::Chamomile, 1}, {ItemId::Lavender, 1}}, 2}},
        {RecipeId::StoneHatchet, ItemId::StoneHatchet, known, {{{ItemId::PineWood, 2}, {ItemId::Granite, 1}}, 2}},
        {RecipeId::WoodenStaff, ItemId::WoodenStaff, known, {{{ItemId::OakWood, 2}}, 1}},
        {RecipeId::HerbalPoultice, ItemId::HerbalPoultice, hidden, {{{ItemId::Berries, 1}, {ItemId::Chamomile, 2}}, 2}},
        {RecipeId::ReinforcedHatchet, ItemId::ReinforcedHatchet, hidden, {{{ItemId::Granite, 2}, {ItemId::MahoganyWood, 2}}, 2}},
        {RecipeId::WoodenBowl, ItemId::WoodenBowl, hidden, {{{ItemId::PineWood, 2}}, 1}},
        {RecipeId::CarvedTalisman, ItemId::CarvedTalisman, hidden, {{{ItemId::Limestone, 1}, {ItemId::MahoganyWood, 1}}, 2}},
        {RecipeId::HerbalRation, ItemId::HerbalRation, hidden, {{{ItemId::Chamomile, 1}, {ItemId::TrailRation, 1}}, 2}},
        {RecipeId::StonePickaxe, ItemId::StonePickaxe, known, {{{ItemId::OakWood, 2}, {ItemId::Granite, 2}}, 2}},
    };
    constexpr std::size_t count = sizeof(expected) / sizeof(*expected);
    std::size_t index = 0;
    registry.for_each_in_order([&](const RecipeEntry& entry) {
        if (index >= count) {
            checks.expect(false, "catalogue has no unexpected recipes");
            return;
        }
        const auto& recipe = expected[index++];
        checks.expect(entry.definition.id == recipe.id, "catalogue visits IDs in ascending order");
        checks.expect(entry.initial_knowledge == recipe.knowledge, "knowledge is independent of the stored ingredients");
        checks.expect(entry.definition.output.item == recipe.output && entry.definition.output.quantity == 1,
                       "each formula produces one correct item");
        checks.expect(registry.find_by_ingredients(recipe.ingredients) == &entry,
                      "both known and undiscovered recipes use the specified formula");
    });
    checks.expect(index == count && registry.size() == count, "all eleven academic recipes are present");
}

} // namespace

int run_recipe_registry_suite()
{
    TestChecks checks;
    test_canonical_lookup(checks);
    test_duplicate_registration(checks);
    test_validation(checks);
    test_hash_collision(checks);
    test_full_rollback(checks);
    test_academic_catalogue(checks);
    return checks.finish("Recipe registry");
}
