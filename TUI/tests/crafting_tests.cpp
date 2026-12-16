#include "genesis/game/game.hpp"
#include "genesis/game/saved_game.hpp"
#include "test_support.hpp"

#include <cstddef>
#include <cstdlib>
#include <limits>
#include <new>
#include <variant>

namespace {
bool fail_next_allocation = false;
}

// Inject only in this test executable. No allocator hook is needed in game code.
void* operator new(std::size_t size)
{
    if (fail_next_allocation) {
        fail_next_allocation = false;
        throw std::bad_alloc{};
    }
    if (void* memory = std::malloc(size == 0 ? 1 : size)) {
        return memory;
    }
    throw std::bad_alloc{};
}

void operator delete(void* memory) noexcept
{
    std::free(memory);
}

void operator delete(void* memory, std::size_t) noexcept
{
    ::operator delete(memory);
}

namespace {

using namespace genesis::game;
using genesis::test::TestChecks;

int quantity(const Inventory& inventory, ItemId id)
{
    const auto* item = inventory.find(id);
    return item ? item->quantity : 0;
}

std::unique_ptr<Game> stocked_game(Turn turn = 0)
{
    SavedGame saved;
    saved.seed = 42;
    saved.turn = turn;
    saved.items[saved.item_count++] = {ItemId::PineWood, 3};
    saved.items[saved.item_count++] = {ItemId::Granite, 2};
    saved.items[saved.item_count++] = {ItemId::Lavender, 2};
    return Game::restore(saved);
}

void expect_journal(TestChecks& checks, const Game& game, bool learned_sachet)
{
    const RecipeId initially_known[] = {
        RecipeId::TrailRation, RecipeId::StoneMarker, RecipeId::StoneHatchet, RecipeId::WoodenStaff, RecipeId::StonePickaxe
    };
    const RecipeId with_discovery[] = {
        RecipeId::TrailRation, RecipeId::StoneMarker, RecipeId::HerbSachet, RecipeId::StoneHatchet,
        RecipeId::WoodenStaff, RecipeId::StonePickaxe
    };
    const auto* expected = learned_sachet ? with_discovery : initially_known;
    const std::size_t count = learned_sachet ? 6 : 5;
    std::size_t seen = 0;
    game.visit_known_recipes([&](const RecipeDefinition& recipe) {
        checks.expect(seen < count && expected[seen] == recipe.id,
                      "journal lists only known recipes in ID order");
        ++seen;
    });
    checks.expect(seen == count, "journal lists each known recipe once");
    checks.expect((game.known_recipe(RecipeId::HerbSachet) != nullptr) == learned_sachet
                      && !game.known_recipe(RecipeId::HerbalPoultice), "lookup hides undiscovered formulas");
}

void test_known_crafting(TestChecks& checks)
{
    auto session = stocked_game();
    auto& game = *session;
    expect_journal(checks, game, false);
    const auto* recipe = game.known_recipe(RecipeId::StoneHatchet);
    checks.expect(recipe && recipe->output.item == ItemId::StoneHatchet, "known recipe lookup works at spawn");
    const auto result = game.craft_known(RecipeId::StoneHatchet);
    checks.expect(result.status == CraftStatus::Crafted && result.output.item == ItemId::StoneHatchet
                      && result.output.quantity == 1 && !result.discovered && game.turn() == 1,
                  "crafting a known recipe at spawn produces an item and advances time once");
    const auto& inventory = game.inventory();
    checks.expect(quantity(inventory, ItemId::PineWood) == 1 && quantity(inventory, ItemId::Granite) == 1
                      && quantity(inventory, ItemId::Lavender) == 2 && quantity(inventory, ItemId::StoneHatchet) == 1,
                  "crafting consumes exact ingredients and keeps unrelated items");
    checks.expect(game.craft_known(RecipeId::StoneHatchet).status == CraftStatus::InsufficientMaterials
                      && game.turn() == 1 && quantity(inventory, ItemId::PineWood) == 1
                      && quantity(inventory, ItemId::Granite) == 1 && quantity(inventory, ItemId::StoneHatchet) == 1,
                  "insufficient materials leave inventory and time untouched");
    expect_journal(checks, game, false);
    int actions = 0;
    game.visit_history([&](const ActionRecord& record) {
        const auto* action = std::get_if<CraftAction>(&record.detail);
        checks.expect(record.turn == 1 && action && action->recipe == RecipeId::StoneHatchet && !action->discovered,
                      "history records only the successful known craft");
        ++actions;
    });
    checks.expect(actions == 1, "failed craft leaves history alone");
}

void collect_sachet_materials(Game& game, TestChecks& checks)
{
    checks.expect(game.move(Direction::North) == MoveResult::Moved && game.gather().species == ResourceSpecies::Chamomile,
                  "gather the northern garden chamomile");
    checks.expect(game.move(Direction::South) == MoveResult::Moved && game.move(Direction::South) == MoveResult::Moved
                      && game.gather().species == ResourceSpecies::Lavender, "gather the southern garden lavender");
}

void test_discovery(TestChecks& checks)
{
    Game game(42);
    collect_sachet_materials(game, checks);
    const Turn before = game.turn();
    const IngredientList reversed{{{ItemId::Lavender, 1}, {ItemId::Chamomile, 1}}, 2};
    const IngredientList wrong_quantity{{{ItemId::Lavender, 1}, {ItemId::Chamomile, 2}}, 2};
    checks.expect(game.craft_known(RecipeId::HerbSachet).status == CraftStatus::UnknownRecipe
                      && game.experiment(wrong_quantity).status == CraftStatus::NoMatchingRecipe
                      && game.turn() == before, "hidden ID and wrong amounts fail without using a turn");
    expect_journal(checks, game, false);
    checks.expect(quantity(game.inventory(), ItemId::Chamomile) == 1 && quantity(game.inventory(), ItemId::Lavender) == 1,
                  "failed discovery leaves the selected ingredients in inventory");

    const auto result = game.experiment(reversed);
    checks.expect(result.status == CraftStatus::Crafted && result.discovered && result.output.item == ItemId::HerbSachet
                      && game.turn() == before + 1, "an order-independent experiment crafts and discovers its recipe");
    checks.expect(quantity(game.inventory(), ItemId::Chamomile) == 0 && quantity(game.inventory(), ItemId::Lavender) == 0
                      && quantity(game.inventory(), ItemId::HerbSachet) == 1, "discovery consumes the ingredients");
    expect_journal(checks, game, true);
    checks.expect(game.experiment(reversed).status == CraftStatus::InsufficientMaterials && game.turn() == before + 1,
                  "a second attempt without materials does not duplicate discovery");

    for (int step = 0; step < 8; ++step) {
        checks.expect(game.wait() == WaitResult::Waited, "allow both ingredients to regenerate");
    }
    checks.expect(game.move(Direction::North) == MoveResult::Moved, "return to spawn before collecting again");
    collect_sachet_materials(game, checks);
    const auto repeated = game.craft_known(RecipeId::HerbSachet);
    checks.expect(repeated.status == CraftStatus::Crafted && !repeated.discovered
                      && quantity(game.inventory(), ItemId::HerbSachet) == 2,
                  "a discovered recipe is craftable by ID and stacks its output without another discovery");
    expect_journal(checks, game, true);
    const Game other_player(42);
    expect_journal(checks, other_player, false);
    int discoveries = 0;
    game.visit_history([&](const ActionRecord& record) {
        if (const auto* action = std::get_if<CraftAction>(&record.detail)) {
            discoveries += action->discovered;
        }
    });
    checks.expect(discoveries == 1, "only the first successful experiment records a discovery");
}

void test_invalid_inputs(TestChecks& checks)
{
    auto session = stocked_game();
    auto& game = *session;
    IngredientList oversized;
    oversized.count = IngredientList::capacity + 1;
    const IngredientList misses[] = {
        {}, oversized, {{{ItemId::PineWood, -2}, {ItemId::Granite, 1}}, 2},
        {{{ItemId::PineWood, 2}, {ItemId::Granite, 0}}, 2},
        {{{static_cast<ItemId>(99), 1}}, 1},
        {{{ItemId::PineWood, 1}}, 1}
    };
    for (const auto& list : misses) {
        checks.expect(game.experiment(list).status == CraftStatus::NoMatchingRecipe,
                      "invalid or unrecognized combinations fail without revealing recipes");
    }
    checks.expect(game.craft_known(RecipeId::Invalid).status == CraftStatus::UnknownRecipe
                      && game.craft_known(static_cast<RecipeId>(65535)).status == CraftStatus::UnknownRecipe,
                  "invalid and absent IDs give a generic failure");
    checks.expect(game.turn() == 0 && quantity(game.inventory(), ItemId::PineWood) == 3
                      && quantity(game.inventory(), ItemId::Granite) == 2,
                  "failed experiments do not spend inventory or time");
    game.visit_history([&](const ActionRecord&) { checks.expect(false, "failure must not record history"); });
    expect_journal(checks, game, false);
    const IngredientList repeated{{{ItemId::PineWood, 1}, {ItemId::Granite, 1}, {ItemId::PineWood, 1}}, 3};
    const auto result = game.experiment(repeated);
    checks.expect(result.status == CraftStatus::Crafted && result.output.item == ItemId::StoneHatchet
                      && !result.discovered && quantity(game.inventory(), ItemId::PineWood) == 1,
                  "a successful experiment merges repeated records and does not rediscover a known recipe");
}

void test_output_allocation_failure(TestChecks& checks)
{
    Game game(42);
    collect_sachet_materials(game, checks);
    const Turn before = game.turn();
    const IngredientList ingredients{{{ItemId::Chamomile, 1}, {ItemId::Lavender, 1}}, 2};

    fail_next_allocation = true;
    const auto result = game.experiment(ingredients);
    const bool injected = !fail_next_allocation;
    fail_next_allocation = false;

    checks.expect(injected && result.status == CraftStatus::AllocationFailed, "reject a failed output node allocation");
    checks.expect(game.turn() == before && !game.known_recipe(RecipeId::HerbSachet)
                      && !game.inventory().find(ItemId::HerbSachet)
                      && quantity(game.inventory(), ItemId::Chamomile) == 1
                      && quantity(game.inventory(), ItemId::Lavender) == 1,
                  "failed allocation preserves time, discovery knowledge, and both materials");
    int actions = 0;
    game.visit_history([&](const ActionRecord&) { ++actions; });
    checks.expect(actions == 5, "a failed allocation leaves history unchanged");
    const auto retry = game.experiment(ingredients);
    checks.expect(retry.status == CraftStatus::Crafted && retry.discovered && game.turn() == before + 1,
                  "the same attempt can succeed and discover the recipe after allocation recovers");
}

void test_inventory_transaction(TestChecks& checks)
{
    Inventory inventory;
    const int maximum = std::numeric_limits<int>::max();
    checks.expect(inventory.add(ItemId::Bread, maximum) && inventory.add(ItemId::Stone, 2)
                      && inventory.add(ItemId::Wood, 1), "set up a full output stack and separate inputs");
    const IngredientList stone{{{ItemId::Stone, 2}}, 1};
    checks.expect(inventory.exchange(stone, {ItemId::Bread, 1}) == ExchangeResult::OutputOverflow
                      && quantity(inventory, ItemId::Stone) == 2 && quantity(inventory, ItemId::Bread) == maximum,
                  "output overflow does not consume a fully accounted input");
    const IngredientList short_mix{{{ItemId::Stone, 1}, {ItemId::Wood, 1}, {ItemId::Wood, 1}}, 3};
    checks.expect(inventory.exchange(short_mix, {ItemId::TrailRation, 1}) == ExchangeResult::InsufficientItems
                      && quantity(inventory, ItemId::Stone) == 2 && quantity(inventory, ItemId::Wood) == 1
                      && !inventory.find(ItemId::TrailRation), "insufficient merged input cannot partially commit");
    checks.expect(inventory.exchange(stone, {ItemId::TrailRation, 0}) == ExchangeResult::InvalidAmounts
                      && quantity(inventory, ItemId::Stone) == 2, "invalid output leaves inputs alone");
    const IngredientList merged_overflow{{{ItemId::Bread, maximum}, {ItemId::Bread, 1}}, 2};
    checks.expect(inventory.exchange(merged_overflow, {ItemId::TrailRation, 1}) == ExchangeResult::InvalidAmounts
                      && quantity(inventory, ItemId::Bread) == maximum, "repeated input overflow is rejected");

    const IngredientList overlap{{{ItemId::Bread, 1}, {ItemId::Stone, 2}, {ItemId::Bread, 1}}, 3};
    const auto* retained = inventory.find(ItemId::Bread);
    checks.expect(inventory.exchange(overlap, {ItemId::Bread, 3}) == ExchangeResult::OutputOverflow
                      && quantity(inventory, ItemId::Stone) == 2 && quantity(inventory, ItemId::Bread) == maximum,
                  "overlapping output still rejects a quantity above the final limit");
    checks.expect(inventory.exchange(overlap, {ItemId::Bread, 2}) == ExchangeResult::Exchanged
                      && quantity(inventory, ItemId::Bread) == maximum && inventory.find(ItemId::Bread) == retained
                      && !inventory.find(ItemId::Stone), "overlapping output checks the final quantity and reuses its node");
    const IngredientList wood{{{ItemId::Wood, 1}}, 1};
    const auto* wood_node = inventory.find(ItemId::Wood);
    checks.expect(inventory.exchange(wood, {ItemId::Wood, 3}) == ExchangeResult::Exchanged
                      && inventory.find(ItemId::Wood) == wood_node && quantity(inventory, ItemId::Wood) == 3,
                  "consuming the entire overlapping input avoids deleting and reallocating its node");
}

void test_crafting_turn(TestChecks& checks)
{
    Game game(42);
    checks.expect(game.move(Direction::North) == MoveResult::Moved && game.gather().status == GatherStatus::Gathered
                      && game.gather().status == GatherStatus::Gathered, "gather garden resources before crafting");
    for (int step = 0; step < 5; ++step) {
        checks.expect(game.wait() == WaitResult::Waited, "wait until turn eight");
    }
    const auto* berries = game.world().resource_at({17, 9});
    checks.expect(berries && berries->state == ResourceState::Depleted && berries->regeneration_turn == 9,
                  "berries remain depleted before the crafting turn");
    const Position player = game.player_position();
    const auto cooked = game.craft_known(RecipeId::TrailRation);
    WorldRoute route;
    checks.expect(cooked.status == CraftStatus::Crafted && game.turn() == 9 && berries
                      && berries->state == ResourceState::Available
                      && quantity(game.inventory(), ItemId::Berries) == 1 && quantity(game.inventory(), ItemId::TrailRation) == 1,
                  "crafting consumes ingredients and triggers regeneration on its turn");
    checks.expect(game.player_position().x == player.x && game.player_position().y == player.y
                      && game.navigation().find_route(player, World::west_gate, route) && route.length == 14,
                  "crafting leaves position and route topology unchanged");

    const Turn limit = std::numeric_limits<Turn>::max();
    auto final_session = stocked_game(limit);
    auto& last = *final_session;
    checks.expect(last.craft_known(RecipeId::StoneHatchet).status == CraftStatus::TurnLimitReached
                      && last.turn() == limit && quantity(last.inventory(), ItemId::PineWood) == 3
                      && !last.inventory().find(ItemId::StoneHatchet), "turn overflow rejects crafting before inventory commits");
    last.visit_history([&](const ActionRecord&) { checks.expect(false, "turn overflow cannot leave an action"); });
}

void test_recent_history(TestChecks& checks)
{
    auto session = stocked_game();
    auto& game = *session;
    for (int index = 0; index < Game::history_capacity; ++index) {
        checks.expect(game.wait() == WaitResult::Waited, "fill history with successful waits");
    }
    checks.expect(game.move(Direction::North) == MoveResult::Moved && game.gather().status == GatherStatus::Gathered
                      && game.craft_known(RecipeId::StoneHatchet).status == CraftStatus::Crafted
                      && game.wait() == WaitResult::Waited && game.turn() == 68,
                  "all four successful action types are still accepted after history capacity");
    for (int pass = 0; pass < 2; ++pass) {
        Turn expected = 68;
        game.visit_history([&](const ActionRecord& record) {
            checks.expect(expected >= 5 && record.turn == expected, "the newest 64 actions stay in reverse turn order");
            if (expected == 68) {
                checks.expect(std::holds_alternative<WaitAction>(record.detail), "newest wait was kept");
            } else if (expected == 67) {
                checks.expect(std::holds_alternative<CraftAction>(record.detail), "newest craft was kept");
            } else if (expected == 66) {
                checks.expect(std::holds_alternative<GatherAction>(record.detail), "newest gathering was kept");
            } else if (expected == 65) {
                checks.expect(std::holds_alternative<MoveAction>(record.detail), "newest move was kept");
            }
            if (expected > 0) {
                --expected;
            }
        });
        checks.expect(expected == 4, "history contains exactly 64 records and viewing is non-destructive");
    }
}

} // namespace

int run_crafting_suite()
{
    TestChecks checks;
    test_known_crafting(checks);
    test_discovery(checks);
    test_invalid_inputs(checks);
    test_output_allocation_failure(checks);
    test_inventory_transaction(checks);
    test_crafting_turn(checks);
    test_recent_history(checks);
    return checks.finish("Crafting and discovery");
}
