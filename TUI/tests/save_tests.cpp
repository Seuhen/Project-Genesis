#include "genesis/game/saved_game.hpp"
#include "genesis/persistence/save.hpp"
#include "test_support.hpp"

#include <fstream>
#include <random>

namespace {

using namespace genesis::game;
using namespace genesis::persistence;
using genesis::test::TestChecks;
namespace fs = std::filesystem;

void compare(TestChecks& checks, const SavedGame& first, const SavedGame& second)
{
    checks.expect(first.seed == second.seed && first.turn == second.turn && first.player == second.player,
                  "seed, turn and position round trip");
    checks.expect(first.item_count == second.item_count && first.discovery_count == second.discovery_count
                      && first.pending_count == second.pending_count && first.supply_charges == second.supply_charges
                      && first.resource_catalogue == second.resource_catalogue,
                  "all variable-length state and remaining supply charges round trip");
    for (std::size_t index = 0; index < first.item_count && index < second.item_count; ++index) {
        checks.expect(first.items[index].item == second.items[index].item
                          && first.items[index].quantity == second.items[index].quantity,
                      "item IDs, quantities and linked-list order round trip");
    }
    for (std::size_t index = 0; index < first.discovery_count && index < second.discovery_count; ++index) {
        checks.expect(first.discoveries[index] == second.discoveries[index], "learned recipes round trip");
    }
    for (std::size_t index = 0; index < first.pending_count && index < second.pending_count; ++index) {
        checks.expect(first.pending[index].position == second.pending[index].position
                          && first.pending[index].turn == second.pending[index].turn,
                      "pending coordinates and absolute deadlines stay in FIFO order");
    }
    for (int index = 0; index < tool_slot_count; ++index) {
        checks.expect(first.gear[index] == second.gear[index], "equipped slots round trip");
    }
    for (int index = 0; index < skill_count; ++index) {
        checks.expect(first.xp[index] == second.xp[index], "activity XP round trips");
    }
}

void test_file_roundtrip(TestChecks& checks, const fs::path& file)
{
    Game game(42);
    checks.expect(load(file).status == SaveStatus::Missing, "missing save is distinguished");
    checks.expect(save(game, file) == SaveStatus::Ok, "initial save succeeds");
    game.move(Direction::North);
    game.gather({15, 9});
    game.gather({17, 9});
    game.craft_known(RecipeId::TrailRation);
    game.use_item(ItemId::TrailRation);
    checks.expect(save(game, file) == SaveStatus::Ok, "a running supply bonus can be saved");
    auto supplied = load(file);
    checks.expect(supplied.game && supplied.game->supply_charges() == 2, "supply charges round trip through the file");
    game.move(Direction::South);
    game.move(Direction::South);
    game.gather({17, 11});
    game.experiment({{{ItemId::Lavender, 1}, {ItemId::Chamomile, 1}}, 2});
    game.use_item(ItemId::HerbSachet);
    game.move(Direction::North);
    game.move(Direction::East);
    game.move(Direction::East);
    game.gather(World::tutorial_granite);
    game.gather(World::tutorial_pine);
    game.craft_known(RecipeId::StoneHatchet);
    game.use_item(ItemId::StoneHatchet);

    const auto before = game.snapshot();
    checks.expect(before.discovery_count == 1 && before.pending_count >= 2 && before.turn == 14
                      && before.supply_charges == 0 && before.resource_catalogue != 0
                      && game.equipped(ToolSlot::Field) == ItemId::HerbSachet
                      && game.equipped(ToolSlot::Axe) == ItemId::StoneHatchet,
                  "round trip starts from a played game with discoveries, equipment and pending events");
    checks.expect(save(game, file) == SaveStatus::Ok, "save replaces the previous slot");
    auto loaded = load(file);
    checks.expect(loaded.status == SaveStatus::Ok && loaded.game, "the replacement loads as a new session");
    if (!loaded.game) return;
    compare(checks, before, loaded.game->snapshot());
    for (std::size_t index = 0; index < before.pending_count; ++index) {
        const auto* node = loaded.game->world().resource_at(before.pending[index].position);
        checks.expect(node && node->state == ResourceState::Depleted && node->regeneration_turn == before.pending[index].turn,
                      "pending records reconstruct depleted nodes");
    }
    for (int turn = 0; turn < 20; ++turn) {
        game.wait();
        loaded.game->wait();
        compare(checks, game.snapshot(), loaded.game->snapshot());
    }
    checks.expect(loaded.game->gather(World::tutorial_pine).quantity == 3,
                  "loaded equipment still boosts the regenerated Pine");
}

void test_invalid_state(TestChecks& checks)
{
    SavedGame state;
    state.seed = 42;
    state.player = World::tutorial_pine;
    checks.expect(!Game::restore(state), "save cannot place the player on a blocking tree");
    state.player = World::spawn;
    state.gear[0] = ItemId::StoneHatchet;
    checks.expect(!Game::restore(state), "equipped item must exist in inventory");
    state.gear[0] = no_tool;
    state.items[0] = state.items[1] = {ItemId::Granite, 1};
    state.item_count = 2;
    checks.expect(!Game::restore(state), "save rejects duplicate stack IDs");
    state.item_count = 1;
    state.items[0].quantity = -1;
    checks.expect(!Game::restore(state), "save rejects nonpositive quantities");
    state.items[0].quantity = 1;
    state.xp[0] = maximum_xp + 1;
    checks.expect(!Game::restore(state), "save rejects skill values past their cap");
    state.xp[0] = 0;
    state.discoveries[0] = RecipeId::StoneHatchet;
    state.discovery_count = 1;
    checks.expect(!Game::restore(state), "a starting recipe is not a player discovery");
    state.discovery_count = 0;
    state.turn = 12;
    state.pending[0] = {World::tutorial_pine, 12};
    state.pending_count = 1;
    checks.expect(!Game::restore(state), "save rejects regrowth already due");
    state.pending[0].turn = 23;
    checks.expect(!Game::restore(state), "save rejects a deadline too far beyond the current turn");
    state.pending[0].turn = 20;
    state.pending[1] = {World::tutorial_pine, 21};
    state.pending_count = 2;
    checks.expect(!Game::restore(state), "save rejects two pending events for one resource");
    state.pending[1] = {World::tutorial_granite, 22};
    checks.expect(!Game::restore(state), "save rejects events out of gather order");
    state.pending[1].turn = 27;
    state.supply_charges = 1;
    state.resource_catalogue = 1u;
    checks.expect(!Game::restore(state), "save rejects a catalogue record for no resource");
    state.resource_catalogue = 1u << static_cast<unsigned>(ResourceSpecies::Count);
    checks.expect(!Game::restore(state), "save rejects an out-of-range catalogue bit");
    state.resource_catalogue = 0;
    auto loaded = Game::restore(state);
    checks.expect(loaded && loaded->supply_charges() == 1 && loaded->snapshot().pending_count == 2,
                  "valid state accepts pending events and preserves a running supply bonus");
}

void test_bad_files(TestChecks& checks, const fs::path& file)
{
    const auto try_file = [&](std::string_view contents, SaveStatus expected, const char* message) {
        std::ofstream(file, std::ios::binary) << contents;
        const auto result = load(file);
        checks.expect(result.status == expected && !result.game, message);
    };
    try_file("GENESIS 99\n", SaveStatus::Incompatible, "future format is rejected before parsing fields");
    try_file("GENESIS 1\nworld 42 2\n", SaveStatus::Invalid, "truncated save is rejected");
    try_file("GENESIS 1\nworld -1 0 16 10\n", SaveStatus::Invalid, "negative unsigned values are rejected");
    try_file("GENESIS 1\nworld 42 0 16 10\ninventory 900\n", SaveStatus::Invalid, "record counts are bounded");
    try_file("GENESIS 1\nworld 42 0 16 10\ninventory 0\ngear 22 22 22\nskills 0 0 0 0\n"
             "supplies 0\ndiscoveries 0\npending 0\nend\ntrailing", SaveStatus::Invalid, "trailing data is rejected");
    try_file(std::string(9000, 'X'), SaveStatus::Invalid, "oversize save is rejected before parsing");
}

} // namespace

int run_save_suite()
{
    TestChecks checks;
    const fs::path directory = "save-check-" + std::to_string(std::random_device{}());
    if (!fs::create_directory(directory)) {
        checks.expect(false, "create an isolated test slot");
        return checks.finish("Local persistence");
    }
    const auto file = directory / "slot.genesis";
    test_file_roundtrip(checks, file);
    test_invalid_state(checks);
    test_bad_files(checks, file);
    fs::remove(file);
    fs::remove(directory);
    return checks.finish("Local persistence");
}
