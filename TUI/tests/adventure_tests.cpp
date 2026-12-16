#include "genesis/game/route_plan.hpp"
#include "genesis/game/saved_game.hpp"
#include "genesis/persistence/save.hpp"
#include "test_support.hpp"

#include <fstream>
#include <random>
#include <stdexcept>

namespace {

using namespace genesis::game;
using namespace genesis::persistence;
using genesis::test::TestChecks;
namespace fs = std::filesystem;

void require(bool value, const char* message)
{
    if (!value) throw std::runtime_error(message);
}

int count(const Game& game, ItemId item)
{
    const auto* node = game.inventory().find(item);
    return node ? node->quantity : 0;
}

TravelStep walk(Game& game, Position position, Destination destination)
{
    RoutePlan route;
    const auto initial = game.turn();
    require(route.begin(game, position, destination), "route available");
    const auto expected = route.route().length - 1;
    TravelStep status;
    do {
        status = route.step(game);
    } while (status == TravelStep::Moved);
    require(game.turn() - initial == (status == TravelStep::Interrupted ? expected - 1 : expected),
            "route committed exactly its movement steps");
    return status;
}

Interaction speak(Game& game, SiteId id)
{
    const auto& site = site_definition(id);
    require(walk(game, site.tile, Destination::Interact) == TravelStep::Arrived, "walk to site");
    const auto turn = game.turn();
    const auto result = game.interact(site.tile);
    require(result && game.turn() == turn, "site interaction is local and adds no turn");
    return *result;
}

Position source(const Game& game, ResourceSpecies species)
{
    for (int y = 0; y < World::height; ++y) {
        for (int x = 0; x < World::width; ++x) {
            const auto* node = game.world().resource_at({x, y});
            if (node && node->species == species && node->state == ResourceState::Available) return {x, y};
        }
    }
    throw std::runtime_error("source of renewable material missing");
}

void pick(Game& game, Position target)
{
    require(walk(game, target, Destination::Gather) == TravelStep::Arrived, "walk to harvest tile");
    require(game.gather(target).status == GatherStatus::Gathered, "collect material");
}

void cross(Game& game, Position exit, Region next)
{
    require(walk(game, exit, Destination::Ground) == TravelStep::Crossed && game.region() == next,
            "portal changes region once and terminates the local route");
}

void test_playthrough(const fs::path& slot, const fs::path* final_fixture)
{
    auto session = std::make_unique<Game>(42, 0, Mode::Adventure);
    auto& game = *session;
    require(game.adventure()->connections().vertex_count() == 5, "five regions in the live graph");
    int roots = 0;
    game.adventure()->connections().for_each_neighbor(0, [&](int) { ++roots; });
    require(roots == 3, "three outlying roads meet in Brackenvale");
    require(!game.interact(site_definition(SiteId::Mira).tile), "remote dialogue is rejected");
    speak(game, SiteId::Mira);
    pick(game, World::tutorial_pine);
    pick(game, World::tutorial_granite);
    require(game.craft_known(RecipeId::StoneHatchet).status == CraftStatus::Crafted
            && game.use_item(ItemId::StoneHatchet) == UseResult::Equipped, "craft and equip the first axe");
    require(speak(game, SiteId::Mira).chapter_completed && game.adventure()->progress.chapter == Chapter::BeyondWalls,
            "Mira sees the already equipped item");

    cross(game, {0,10}, Region::Elderwood);
    speak(game, SiteId::Rowan);
    pick(game, source(game, ResourceSpecies::Oak));
    pick(game, source(game, ResourceSpecies::Mahogany));
    speak(game, SiteId::ForestShrine);
    cross(game, {39,10}, Region::Brackenvale);
    cross(game, {31,10}, Region::Stonefall);
    speak(game, SiteId::Tamsin);
    const auto moon = source(game, ResourceSpecies::Moonstone);
    require(walk(game, moon, Destination::Gather) == TravelStep::Arrived, "approach moonstone before crafting");
    const auto before_mining = game.turn();
    require(game.gather(moon).status == GatherStatus::ToolRequired && game.turn() == before_mining,
            "tool gate leaves the node and turn intact");
    pick(game, source(game, ResourceSpecies::Granite));
    require(game.craft_known(RecipeId::StonePickaxe).status == CraftStatus::Crafted
            && game.use_item(ItemId::StonePickaxe) == UseResult::Equipped, "craft a pick with gathered oak and granite");
    pick(game, moon);
    require(count(game, ItemId::Moonstone) >= 2 && game.adventure()->progress.mined_moonstone,
            "pickaxe grants access and improves mineral yield");
    cross(game, {0,10}, Region::Brackenvale);
    cross(game, {16,19}, Region::Silvermere);
    require(speak(game, SiteId::Elin).chapter_completed && game.adventure()->progress.chapter == Chapter::Discovery,
            "survey recognizes past visits and mining");
    require(walk(game, {39,17}, Destination::Ground) == TravelStep::Interrupted
            && game.region() == Region::Silvermere, "locked arch cannot take the player early");
    pick(game, source(game, ResourceSpecies::Silverleaf));
    auto turn = game.turn();
    IngredientList invalid{{{ItemId::Silverleaf,1}},1};
    require(game.experiment(invalid).status == CraftStatus::NoMatchingRecipe && game.turn() == turn
            && count(game, ItemId::Silverleaf) == 1, "failed discovery preserves supplies and turn");
    const auto crafted = game.experiment({{{ItemId::Silverleaf,1},{ItemId::Moonstone,1},{ItemId::MahoganyWood,1}},3});
    require(crafted.status == CraftStatus::Crafted && crafted.discovered
            && game.known_recipe(RecipeId::WayfinderLantern) && count(game, ItemId::WayfinderLantern) == 1,
            "reverse-order real ingredients discover the lantern");
    require(game.use_item(ItemId::WayfinderLantern) == UseResult::Equipped && speak(game, SiteId::Elin).chapter_completed,
            "lit lantern unlocks chapter four");
    cross(game, {39,17}, Region::Ruins);
    require(speak(game, SiteId::WestSeal).title == "West seal" && game.objective().done == 1, "first seal counts once");
    require(!speak(game, SiteId::Relic).chapter_completed && game.adventure()->progress.chapter == Chapter::Echoes,
            "relic stays locked until both seals");
    require(save(game, slot) == SaveStatus::Ok, "save a mid-ruins journey");
    if (final_fixture) require(save(game, *final_fixture) == SaveStatus::Ok, "write native smoke fixture");
    auto loaded = load(slot);
    require(loaded.status == SaveStatus::Ok && loaded.game && loaded.game->region() == Region::Ruins
            && loaded.game->turn() == game.turn() && loaded.game->player_position() == game.player_position()
            && loaded.game->equipped(ToolSlot::Field) == ItemId::WayfinderLantern
            && loaded.game->known_recipe(RecipeId::WayfinderLantern) && loaded.game->objective().done == 1,
            "continue restores the region, turn, position, discovery, equipment and first seal");
    auto& resumed = *loaded.game;
    speak(resumed, SiteId::EastSeal);
    const auto before = resumed.projected_yield(ResourceSpecies::Granite);
    require(speak(resumed, SiteId::Relic).chapter_completed && resumed.adventure()->progress.chapter == Chapter::Complete,
            "recover the relic after both seals");
    require(!speak(resumed, SiteId::Relic).chapter_completed
            && resumed.projected_yield(ResourceSpecies::Granite) == before + 1, "one-time permanent reward");
    cross(resumed, {0,17}, Region::Silvermere);
    cross(resumed, {16,0}, Region::Brackenvale);
    require(save(resumed, slot) == SaveStatus::Ok && load(slot).game->adventure()->progress.chapter == Chapter::Complete,
            "finished adventure remains playable and persists");
    auto corrupt = resumed.snapshot();
    corrupt.adventure.inspected &= ~site_bit(SiteId::EastSeal);
    require(!Game::restore(corrupt), "invalid completion flags are rejected");
    corrupt = resumed.snapshot();
    corrupt.adventure.discovered = region_bit(Region::Brackenvale);
    require(!Game::restore(corrupt), "invalid regional discovery is rejected");
}

void test_regrowth_and_cancellation(const fs::path& slot)
{
    Game game(42, 0, Mode::Adventure);
    RoutePlan route;
    require(route.begin(game, {16,19}, Destination::Ground), "find a route from spawn");
    const auto turn = game.turn();
    route.cancel();
    require(route.step(game) == TravelStep::Interrupted && game.turn() == turn, "cancelled route spends no turn");
    require(route.begin(game, {16,19}, Destination::Ground) && game.move(Direction::East) == MoveResult::Moved
            && route.step(game) == TravelStep::Interrupted && game.turn() == turn + 1, "stale route stops after manual movement");
    pick(game, World::tutorial_granite);
    const auto* granite = game.world().resource_at(World::tutorial_granite);
    const auto deadline = granite->regeneration_turn;
    cross(game, {16,19}, Region::Silvermere);
    require(granite->state == ResourceState::Depleted && game.turn() < deadline, "home state persists across the threshold");
    require(save(game, slot) == SaveStatus::Ok, "save an off-region regeneration");
    auto loaded = load(slot);
    require(loaded.game && loaded.game->snapshot().pending[0].region == Region::Brackenvale
            && loaded.game->snapshot().pending[0].turn == deadline, "save preserves the originating region and deadline");
    while (game.turn() < deadline) require(game.wait() == WaitResult::Waited, "advance the global clock");
    require(granite->state == ResourceState::Available && game.region() == Region::Silvermere,
            "home regrows even while the player is elsewhere");
}

void test_v1(const fs::path& slot)
{
    const std::string old =
        "GENESIS 1\nworld 42 5 18 10\ninventory 1\n14 1\ngear 14 22 22\nskills 1 1 0 1\n"
        "supplies 0\ndiscoveries 0\npending 2\n18 9 13\n18 11 19\nend\n";
    std::ofstream(slot, std::ios::binary) << old;
    auto imported = load(slot, true);
    require(imported.game && imported.game->adventure() && imported.game->region() == Region::Brackenvale
            && imported.game->player_position() == Position{18,10} && imported.game->turn() == 5
            && imported.game->equipped(ToolSlot::Axe) == ItemId::StoneHatchet
            && imported.game->equipped(ToolSlot::Pick) == no_tool && imported.game->snapshot().pending_count == 2,
            "v1 promotion preserves equipment, location, clock and pending regrowth");
    std::ifstream file(slot, std::ios::binary);
    require(std::string(std::istreambuf_iterator<char>(file), {}) == old, "import does not write to the old save");
}

} // namespace

int run_adventure_suite()
{
    TestChecks checks;
    const fs::path directory = "adventure-check-" + std::to_string(std::random_device{}());
    fs::create_directory(directory);
    try {
        for (Seed seed = 0; seed < 64; ++seed) {
            const Game generated(seed, 0, Mode::Adventure);
            require(generated.adventure()->connections().vertex_count() == 5, "generated topology");
        }
        test_playthrough(directory / "adventure", nullptr);
        test_regrowth_and_cancellation(directory / "regrowth");
        test_v1(directory / "legacy");
    } catch (const std::exception& error) {
        checks.expect(false, error.what());
    }
    fs::remove(directory / "adventure");
    fs::remove(directory / "regrowth");
    fs::remove(directory / "legacy");
    fs::remove(directory);
    return checks.finish("Five-region adventure");
}
