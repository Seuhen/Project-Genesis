#include "genesis/game/saved_game.hpp"
#include "test_support.hpp"

#include <cstdlib>

namespace {

using namespace genesis::game;
using genesis::test::TestChecks;

int quantity(const Game& game, ItemId item)
{
    const auto* entry = game.inventory().find(item);
    return entry ? entry->quantity : 0;
}

bool walk(Game& game, const WorldRoute& route)
{
    for (std::size_t index = 1; index < route.length; ++index) {
        const auto from = game.player_position();
        const auto to = route.positions[index];
        const auto direction = to.x > from.x ? Direction::East : to.x < from.x ? Direction::West
            : to.y > from.y ? Direction::South : Direction::North;
        if (std::abs(to.x - from.x) + std::abs(to.y - from.y) != 1
            || game.move(direction) != MoveResult::Moved || !(game.player_position() == to)) {
            return false;
        }
    }
    return true;
}

bool gather_material(Game& game, ItemAmount wanted)
{
    // Route to an interaction tile of the nearest reachable source of this item.
    const Position offsets[] = {{0, -1}, {-1, 0}, {0, 1}, {1, 0}};
    while (quantity(game, wanted.item) < wanted.quantity) {
        WorldRoute shortest{}, route{};
        Position target{};
        for (int y = 0; y < World::height; ++y) {
            for (int x = 0; x < World::width; ++x) {
                const auto* node = game.world().resource_at({x, y});
                if (!node || resource_definition(node->species)->item != wanted.item) continue;
                for (const auto offset : offsets) {
                    if (game.navigation().find_route(game.player_position(), {x + offset.x, y + offset.y}, route)
                        && (shortest.length == 0 || route.length < shortest.length)) {
                        shortest = route;
                        target = {x, y};
                    }
                }
            }
        }
        if (shortest.length == 0 || !walk(game, shortest)) return false;
        while (game.world().resource_at(target)->state == ResourceState::Depleted) {
            if (game.wait() != WaitResult::Waited) return false;
        }
        if (game.gather(target).status != GatherStatus::Gathered) return false;
    }
    return true;
}

void test_catalogue_playthrough(TestChecks& checks, Seed seed)
{
    Game game(seed);
    int crafted = 0;
    // Both catalogue indexes are read-only during play. Every input is gathered
    // using the regular exploration loop or is the output of a known precursor.
    game.recipe_diagnostics().for_each_in_order([&](const RecipeEntry& entry) {
        const auto& recipe = entry.definition;
        for (std::size_t index = 0; index < recipe.ingredients.count; ++index) {
            const auto amount = recipe.ingredients.entries[index];
            if (amount.item == ItemId::TrailRation && quantity(game, amount.item) < amount.quantity) {
                checks.expect(gather_material(game, {ItemId::Berries, 2})
                                  && game.craft_known(RecipeId::TrailRation).status == CraftStatus::Crafted,
                              "renew the berry ration precursor");
            } else {
                checks.expect(gather_material(game, amount), "BFS and movement reach renewable recipe materials");
            }
        }
        const auto before = game.turn();
        const bool hidden = entry.initial_knowledge == RecipeKnowledge::Undiscovered;
        const auto result = hidden ? game.experiment(recipe.ingredients) : game.craft_known(recipe.id);
        checks.expect(result.status == CraftStatus::Crafted && result.discovered == hidden
                          && game.turn() == before + 1 && game.known_recipe(recipe.id)
                          && result.output.item == recipe.output.item,
                      "every formula is craftable, advances once and appears in the journal");
        ++crafted;
        const auto use = item_use(recipe.output.item);
        if (use.slot != ToolSlot::Count) {
            const auto turn = game.turn();
            checks.expect(game.use_item(recipe.output.item) == UseResult::Equipped
                              && game.equipped(use.slot) == recipe.output.item && game.turn() == turn,
                          "every gear output is usable without spending time");
            bool applicable = false;
            for (int species = 1; species < static_cast<int>(ResourceSpecies::Count); ++species) {
                applicable = applicable || tool_yield_bonus(recipe.output.item, static_cast<ResourceSpecies>(species)) > 0;
            }
            checks.expect(applicable, "every equipment recipe has a gathering benefit");
        } else {
            checks.expect(use.supply_charges > 0, "every remaining output has a supply benefit");
        }
    });
    checks.expect(crafted == 11 && game.skill_xp(Skill::Crafting) >= crafted, "all eleven recipes award crafting XP");
    int clues = 0;
    game.visit_clues([&](std::string_view) { ++clues; });
    checks.expect(clues == 0, "known recipes no longer appear as field clues");
}

void test_introduction_and_equipment(TestChecks& checks)
{
    Game game(42);
    const auto pine = World::tutorial_pine;
    const auto granite = World::tutorial_granite;
    checks.expect(game.use_item(ItemId::StoneHatchet) == UseResult::NotOwned
                      && game.gather(pine).status == GatherStatus::OutOfRange && game.turn() == 0,
                  "gathering from too far away and using missing gear do nothing");
    checks.expect(game.move(Direction::East) == MoveResult::Moved
                      && game.move(Direction::East) == MoveResult::Moved
                      && game.move(Direction::North) == MoveResult::BlockedTerrain,
                  "the eastern workshop is close and trees block movement");
    const auto first = game.gather(pine);
    checks.expect(first.status == GatherStatus::Gathered && first.quantity == 2 && first.target == pine,
                  "click-equivalent position gathering harvests Pine");
    checks.expect(game.gather(granite).quantity == 2 && game.skill_xp(Skill::Woodcutting) == 1
                      && game.skill_xp(Skill::Mining) == 1, "each gathering category earns its own XP");
    checks.expect(game.craft_known(RecipeId::StoneHatchet).status == CraftStatus::Crafted
                      && quantity(game, ItemId::PineWood) == 0 && quantity(game, ItemId::Granite) == 1,
                  "the first hatchet only uses harvested materials");
    checks.expect(game.use_item(ItemId::StoneHatchet) == UseResult::Equipped
                      && game.projected_yield(ResourceSpecies::Pine) == 3 && game.turn() == 5,
                  "the equipped hatchet yields one extra wood");
    checks.expect(game.craft_known(RecipeId::StoneHatchet).status == CraftStatus::InsufficientMaterials
                      && game.skill_xp(Skill::Crafting) == 1, "failed crafting awards no XP");
    for (int harvest = 2; harvest <= 7; ++harvest) {
        const Turn deadline = game.world().resource_at(pine)->regeneration_turn;
        while (game.turn() < deadline) game.wait();
        const auto result = game.gather(pine);
        checks.expect(result.quantity == (harvest < 7 ? 3 : 4) && result.skill_improved == (harvest == 6),
                      "repeated harvests regrow and the sixth earns a gathering rank");
    }
    checks.expect(game.skill_xp(Skill::Woodcutting) == 7 && game.move(Direction::North) == MoveResult::BlockedTerrain
                      && game.navigation().vertex_at(pine) < 0, "depletion never changes collision or graph vertices");
    checks.expect(game.use_item(ItemId::StoneHatchet) == UseResult::Unequipped
                      && game.projected_yield(ResourceSpecies::Pine) == 3, "unequip removes only the tool's bonus");

    checks.expect(gather_material(game, {ItemId::Berries, 2}) && game.skill_xp(Skill::Herbalism) == 1
                      && game.craft_known(RecipeId::TrailRation).status == CraftStatus::Crafted,
                  "forage earns Herbalism XP and is independently renewable");
    const auto turn = game.turn();
    checks.expect(game.use_item(ItemId::TrailRation) == UseResult::Consumed && game.supply_charges() == 2
                      && game.turn() == turn && quantity(game, ItemId::TrailRation) == 0,
                  "using a supply consumes exactly one item and no turn");
    checks.expect(game.gather({-1, -1}).status == GatherStatus::NoAdjacentResource
                      && game.supply_charges() == 2 && game.turn() == turn, "failed actions never spend a supply charge");
    checks.expect(gather_material(game, {ItemId::Chamomile, 1})
                      && quantity(game, ItemId::Chamomile) == 2 && game.supply_charges() == 1,
                  "the next successful gather includes the supply bonus and spends one charge");
}

void test_diagnostics(TestChecks& checks)
{
    Game game(42, 0, Mode::Adventure);
    checks.expect(game.move(Direction::East) == MoveResult::Moved && game.move(Direction::East) == MoveResult::Moved,
                  "reach the teaching grove");
    game.gather(World::tutorial_granite);
    game.gather(World::tutorial_pine);
    const auto& registry = game.recipe_diagnostics();
    std::size_t nodes = 0, roots = 0, links = 0, occupied = 0, displaced = 0;
    registry.visit_tree([&](RecipeId id, const RecipeEntry& entry, bool root, const RecipeId* left, const RecipeId* right) {
        ++nodes;
        roots += root;
        links += (left != nullptr) + (right != nullptr);
        checks.expect(registry.find_by_id(id) == &entry && (!left || *left < id) && (!right || *right > id),
                      "diagnostic tree links and original lookup refer to the actual nodes");
    });
    registry.visit_slots([&](std::size_t slot, genesis::dsa::HashSlotState state, std::size_t home,
                             std::size_t probes, const RecipeId* id) {
        if (state == genesis::dsa::HashSlotState::Occupied) {
            ++occupied;
            displaced += probes > 1;
            const auto* recipe = registry.find_by_id(*id);
            checks.expect(recipe && home == IngredientHash{}(recipe->definition.ingredients) % RecipeRegistry::index_capacity
                              && (home + probes - 1) % RecipeRegistry::index_capacity == slot
                              && registry.find_by_ingredients(recipe->definition.ingredients) == recipe,
                          "slot home and probe count agree with live hash lookup");
        }
    });
    checks.expect(nodes == registry.size() && occupied == nodes && roots == 1 && links == nodes - 1 && displaced > 0,
                  "all recipes are represented and real occupied-slot collisions are visible");
    const auto pending = game.snapshot();
    checks.expect(pending.pending_count == 2 && pending.pending[0].position == World::tutorial_granite
                      && pending.pending[0].turn > pending.pending[1].turn,
                  "queue diagnostics and snapshot keep FIFO even when the later event becomes due first");
}

} // namespace

int run_academic_suite()
{
    TestChecks checks;
    test_introduction_and_equipment(checks);
    for (const Seed seed : {0u, 42u, 4294967295u}) test_catalogue_playthrough(checks, seed);
    test_diagnostics(checks);
    return checks.finish("Academic gameplay");
}
