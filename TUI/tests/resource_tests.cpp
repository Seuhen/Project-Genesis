#include "genesis/game/game.hpp"
#include "test_support.hpp"

#include <cstddef>
#include <limits>
#include <string_view>
#include <variant>

namespace {

using genesis::game::ActionRecord;
using genesis::game::Direction;
using genesis::game::Game;
using genesis::game::GatherAction;
using genesis::game::GatherStatus;
using genesis::game::Inventory;
using genesis::game::ItemId;
using genesis::game::MoveAction;
using genesis::game::MoveResult;
using genesis::game::Position;
using genesis::game::RegenerateResource;
using genesis::game::ResourceCategory;
using genesis::game::ResourceNode;
using genesis::game::ResourceSpecies;
using genesis::game::ResourceState;
using genesis::game::Seed;
using genesis::game::Tile;
using genesis::game::Turn;
using genesis::game::TurnAdvanced;
using genesis::game::WaitAction;
using genesis::game::WaitResult;
using genesis::game::World;
using genesis::game::WorldEvent;
using genesis::game::WorldEvents;
using genesis::game::WorldRoute;
using genesis::game::item_name;
using genesis::game::resource_definition;
using genesis::test::TestChecks;

constexpr Position chamomile{15, 9};
constexpr Position berries{17, 9};
constexpr Position garden_path{16, 9};
constexpr Position offsets[] = {{0, -1}, {-1, 0}, {0, 1}, {1, 0}};

bool same_position(Position a, Position b)
{
    return a.x == b.x && a.y == b.y;
}

Direction direction_to(Position from, Position to)
{
    if (from.x != to.x) {
        return from.x < to.x ? Direction::East : Direction::West;
    }
    return from.y < to.y ? Direction::South : Direction::North;
}

bool walked(MoveResult result)
{
    return result == MoveResult::Moved;
}

bool waited(WaitResult result)
{
    return result == WaitResult::Waited;
}

void test_catalogue(TestChecks& checks)
{
    struct Expected {
        ResourceSpecies species;
        ResourceCategory category;
        std::string_view item;
        int yield;
        Turn delay;
    };
    constexpr Expected expected[] = {
        {ResourceSpecies::Oak, ResourceCategory::Tree, "Oak Wood", 2, 12},
        {ResourceSpecies::Pine, ResourceCategory::Tree, "Pine Wood", 2, 10},
        {ResourceSpecies::Mahogany, ResourceCategory::Tree, "Mahogany Wood", 1, 18},
        {ResourceSpecies::Granite, ResourceCategory::Rock, "Granite", 2, 15},
        {ResourceSpecies::Limestone, ResourceCategory::Rock, "Limestone", 2, 12},
        {ResourceSpecies::WildBerries, ResourceCategory::BerryPlant, "Berries", 3, 6},
        {ResourceSpecies::Chamomile, ResourceCategory::Herb, "Chamomile", 1, 8},
        {ResourceSpecies::Lavender, ResourceCategory::Herb, "Lavender", 1, 8},
        {ResourceSpecies::Moonstone, ResourceCategory::Rock, "Moonstone", 1, 14},
        {ResourceSpecies::Silverleaf, ResourceCategory::Herb, "Silverleaf", 1, 10},
        {ResourceSpecies::IronOre, ResourceCategory::Rock, "Iron Ore", 2, 16},
    };
    Inventory inventory;
    for (const auto& species : expected) {
        const auto* definition = resource_definition(species.species);
        checks.expect(definition && definition->category == species.category
                          && item_name(definition->item) == species.item && definition->yield == species.yield
                          && definition->regeneration_delay == species.delay,
                      "the catalogue defines the correct resource and provisional balance");
        if (definition) {
            checks.expect(!inventory.find(definition->item), "each species has a distinct inventory item");
            checks.expect(inventory.add(definition->item, definition->yield), "the catalogue item is accepted");
        }
    }
    checks.expect(!inventory.find(ItemId::Wood) && !inventory.find(ItemId::Stone),
                  "harvested species are separate from generic starting materials");
    checks.expect(!resource_definition(ResourceSpecies::None)
                      && !resource_definition(static_cast<ResourceSpecies>(-1))
                      && !resource_definition(ResourceSpecies::Count), "empty or invalid species have no definition");

    const int limit = std::numeric_limits<int>::max();
    checks.expect(inventory.add(ItemId::OakWood, limit - 2) && !inventory.add(ItemId::OakWood, 1),
                  "harvested items use the same checked quantity limit");
    const auto* oak = inventory.find(ItemId::OakWood);
    checks.expect(oak && oak->quantity == limit, "quantity overflow leaves the harvested item unchanged");
}

ResourceSpecies species_at(const World& world, Position position)
{
    const auto* node = world.resource_at(position);
    return node ? node->species : ResourceSpecies::None;
}

void test_generation(TestChecks& checks)
{
    const World first(42);
    const World again(42);
    const World different(123);
    bool changed = false;
    for (int y = 0; y < World::height; ++y) {
        for (int x = 0; x < World::width; ++x) {
            const Position position{x, y};
            const auto species = species_at(first, position);
            checks.expect(species == species_at(again, position), "the same seed reproduces every resource");
            changed = changed || species != species_at(different, position);
        }
    }
    checks.expect(first.seed() == 42 && different.seed() == 123 && changed,
                  "representative different seeds produce different layouts and are retained");

    constexpr Seed seeds[] = {0, 1, 42, 123, std::numeric_limits<Seed>::max()};
    for (const Seed seed : seeds) {
        const Game game(seed);
        const auto& world = game.world();
        WorldRoute route;
        std::size_t total = 0;
        std::size_t counts[static_cast<std::size_t>(ResourceSpecies::Count)]{};
        for (int y = 0; y < World::height; ++y) {
            for (int x = 0; x < World::width; ++x) {
                const Position position{x, y};
                const auto* node = world.resource_at(position);
                if (!node) {
                    continue;
                }
                ++total;
                const auto* definition = resource_definition(node->species);
                checks.expect(definition && node->state == ResourceState::Available
                                  && node->regeneration_turn == 0, "every placed node starts available and defined");
                if (definition) {
                    ++counts[static_cast<std::size_t>(node->species)];
                    const auto kind = definition->category;
                    checks.expect(world.can_enter(position) == (kind != ResourceCategory::Tree
                                      && kind != ResourceCategory::Rock), "collision agrees with resource category");
                }
                checks.expect_value(world.tile_at(position), Tile::Grass, "placement never overwrites protected terrain");
                bool reachable = false;
                for (const Position offset : offsets) {
                    if (game.navigation().find_route(World::spawn, {x + offset.x, y + offset.y}, route)) {
                        reachable = true;
                        break;
                    }
                }
                checks.expect(reachable, "every resource has an orthogonal interaction spot reachable from spawn");
            }
        }
        checks.expect(total == World::resource_capacity, "all placements occupy distinct cells");
        for (std::size_t species = 1; species <= static_cast<std::size_t>(ResourceSpecies::Lavender); ++species) {
            checks.expect(counts[species] > 0, "every Brackenvale species is represented");
        }
        checks.expect(!world.resource_at(World::spawn) && !world.resource_at({-1, 0})
                          && !world.resource_at({World::width, 0}) && !world.resource_at({0, World::height}),
                      "spawn and out-of-bounds positions have no resource");
        const Position gates[] = {World::west_gate, World::east_gate, World::north_gate, World::south_gate};
        for (const Position gate : gates) {
            checks.expect_value(world.tile_at(gate), Tile::Door, "handcrafted gates stay doors");
            checks.expect(game.navigation().find_route(World::spawn, gate, route), "all gates remain connected");
        }
    }
}

void test_gathering_and_regeneration(TestChecks& checks)
{
    Game game(42);
    const auto& world = game.world();
    checks.expect(game.gather().status == GatherStatus::NoAdjacentResource && game.turn() == 0,
                  "an empty interaction does not advance time");
    checks.expect(game.move(Direction::North) == MoveResult::Moved, "approach the starter garden");
    checks.expect(!game.nearby_resource(Direction::North)
                      && game.nearby_resource(Direction::West) == world.resource_at(chamomile)
                      && game.nearby_resource(Direction::East) == world.resource_at(berries) && game.turn() == 1,
                  "resource inspection exposes adjacent species without advancing time");
    WorldRoute route;
    checks.expect(game.navigation().find_route(garden_path, chamomile, route) && route.length == 2,
                  "an available herb occupies a walkable tile");
    const auto herbs = game.gather();
    const auto* herb = world.resource_at(chamomile);
    checks.expect(herbs.status == GatherStatus::Gathered && herbs.species == ResourceSpecies::Chamomile
                      && herbs.quantity == 1 && herb && herb->state == ResourceState::Depleted
                      && herb->regeneration_turn == 10 && game.turn() == 2,
                  "west wins over east and chamomile is due eight turns after the gathering turn");
    const auto fruit = game.gather();
    const auto* berry = world.resource_at(berries);
    checks.expect(fruit.status == GatherStatus::Gathered && fruit.species == ResourceSpecies::WildBerries
                      && fruit.quantity == 3 && berry && berry->state == ResourceState::Depleted
                      && berry->regeneration_turn == 9 && game.turn() == 3,
                  "a depleted west target is skipped and berries receive an earlier deadline");
    checks.expect(game.gather().status == GatherStatus::Depleted && game.turn() == 3,
                  "depleted resources cannot be gathered twice or advance time");
    const auto* herb_stack = game.inventory().find(ItemId::Chamomile);
    const auto* berry_stack = game.inventory().find(ItemId::Berries);
    checks.expect(herb_stack && herb_stack->quantity == 1 && berry_stack && berry_stack->quantity == 3,
                  "successful gathering adds the right yield; failed gathering adds nothing");
    checks.expect(same_position(game.player_position(), garden_path)
                      && game.navigation().find_route(garden_path, chamomile, route) && route.length == 2,
                  "gathering leaves the player and herb walkability unchanged");
    if (!herb || !berry) {
        return;
    }
    while (game.turn() < 8) {
        if (!waited(game.wait())) {
            checks.expect(false, "waiting must advance toward the first deadline");
            return;
        }
    }
    checks.expect(herb->state == ResourceState::Depleted && berry->state == ResourceState::Depleted,
                  "neither resource regenerates before its deadline");
    checks.expect(game.wait() == WaitResult::Waited && game.turn() == 9
                      && berry->state == ResourceState::Available && berry->regeneration_turn == 0
                      && herb->state == ResourceState::Depleted, "later-enqueued berries regenerate first at turn nine");
    checks.expect(game.wait() == WaitResult::Waited && game.turn() == 10
                      && herb->state == ResourceState::Available && herb->regeneration_turn == 0,
                  "the deferred chamomile regenerates exactly at turn ten");
    checks.expect(game.navigation().find_route(garden_path, chamomile, route) && route.length == 2,
                  "the same navigation snapshot still routes to the regenerated herb");
    checks.expect(game.gather().status == GatherStatus::Gathered && herb_stack && herb_stack->quantity == 2
                      && herb->regeneration_turn == 19, "a new depletion stacks items and schedules a new deadline");
}

void test_blocking_resource(ResourceCategory category, TestChecks& checks)
{
    Game game(42);
    WorldRoute approach;
    Position target;
    const ResourceNode* resource = nullptr;
    for (int y = 0; y < World::height && !resource; ++y) {
        for (int x = 0; x < World::width && !resource; ++x) {
            const auto* candidate = game.world().resource_at({x, y});
            if (!candidate || resource_definition(candidate->species)->category != category) {
                continue;
            }
            for (const Position step : offsets) {
                if (game.navigation().find_route(World::spawn, {x + step.x, y + step.y}, approach)) {
                    resource = candidate;
                    target = {x, y};
                    break;
                }
            }
        }
    }
    checks.expect(resource != nullptr, "find a reachable blocking resource");
    if (!resource) {
        return;
    }
    for (std::size_t step = 1; step < approach.length; ++step) {
        checks.expect(walked(game.move(direction_to(approach.positions[step - 1], approach.positions[step]))),
                      "every approach step agrees with live movement");
    }
    const Position player = game.player_position();
    const auto direction = direction_to(player, target);
    WorldRoute route;
    checks.expect(game.move(direction) == MoveResult::BlockedTerrain
                      && !game.navigation().find_route(player, target, route), "an available tree or rock blocks both movement and BFS");
    for (int attempt = 0; attempt < 4 && resource->state == ResourceState::Available; ++attempt) {
        const auto result = game.gather().status;
        checks.expect(result == GatherStatus::Gathered,
                      "gather adjacent nodes until the chosen blocking resource is depleted");
    }
    checks.expect(resource->state == ResourceState::Depleted && !game.world().can_enter(target)
                      && game.move(direction) == MoveResult::BlockedTerrain
                      && !game.navigation().find_route(player, target, route),
                  "depletion does not make a blocking node traversable");
    const auto deadline = resource->regeneration_turn;
    while (game.turn() < deadline) {
        if (!waited(game.wait())) {
            checks.expect(false, "waiting must advance toward the blocking resource deadline");
            return;
        }
    }
    checks.expect(resource->state == ResourceState::Available && !game.world().can_enter(target)
                      && !game.navigation().find_route(player, target, route),
                  "regeneration preserves blocking behavior and the BFS snapshot");
}

void test_history(TestChecks& checks)
{
    Game game(42);
    checks.expect(game.move(Direction::North) == MoveResult::Moved && game.gather().status == GatherStatus::Gathered
                      && game.wait() == WaitResult::Waited, "perform a move, a gathering action and a wait");
    for (int visit = 0; visit < 2; ++visit) {
        Turn expected = 3;
        game.visit_history([&](const ActionRecord& record) {
            checks.expect(expected > 0 && record.turn == expected, "mixed actions remain newest first");
            if (expected == 3) {
                checks.expect(std::holds_alternative<WaitAction>(record.detail), "wait uses its own payload");
            } else if (expected == 2) {
                const auto* gather = std::get_if<GatherAction>(&record.detail);
                checks.expect(gather && same_position(gather->target, chamomile) && gather->quantity == 1
                                  && gather->species == ResourceSpecies::Chamomile, "gather stores its target and yield");
            } else if (expected == 1) {
                checks.expect(std::holds_alternative<MoveAction>(record.detail), "movement still uses its own payload");
            }
            if (expected > 0) {
                --expected;
            }
        });
        checks.expect(expected == 0, "viewing the history does not consume it");
    }
    checks.expect(game.turn() == 3 && same_position(game.player_position(), garden_path),
                  "viewing, gathering and waiting leave position alone");

    while (game.turn() < Game::history_capacity) {
        if (!waited(game.wait())) {
            checks.expect(false, "waiting must advance toward history capacity");
            return;
        }
    }
    checks.expect(game.gather().status == GatherStatus::Gathered
                      && game.wait() == WaitResult::Waited && game.turn() == 66,
                  "gathering and waiting continue without warnings after history fills");
    Turn expected = 66;
    game.visit_history([&](const ActionRecord& record) {
        checks.expect(record.turn == expected, "history contains consecutive recent actions");
        if (expected == 66) {
            checks.expect(std::holds_alternative<WaitAction>(record.detail), "the newest wait is recorded");
        } else if (expected == 65) {
            checks.expect(std::holds_alternative<GatherAction>(record.detail), "the newest gather is recorded");
        }
        if (expected > 0) {
            --expected;
        }
    });
    checks.expect(expected == 2, "only the newest 64 actions remain");
}

void test_event_capacity(TestChecks& checks)
{
    WorldEvents events;
    for (std::size_t index = 0; index < World::adventure_resource_capacity; ++index) {
        checks.expect(events.enqueue(RegenerateResource{{static_cast<int>(index), 0}, 30}),
                      "reserve one regeneration per resource");
    }
    checks.expect(events.has_room(1) && !events.has_room(2), "only the immediate turn slot remains");
    checks.expect(events.enqueue(TurnAdvanced{1}) && !events.enqueue(TurnAdvanced{2})
                      && !events.has_room(1), "the full queue explicitly rejects another event");
    int handled = 0;
    events.process_due(1, [&](const WorldEvent& event) {
        checks.expect(std::holds_alternative<TurnAdvanced>(event), "future events are not processed early");
        ++handled;
    });
    checks.expect(handled == 1 && events.has_room(1) && !events.has_room(2),
                  "a full starting batch safely requeues future events and frees only its due event");
    int next = 0;
    events.process_due(30, [&](const WorldEvent& event) {
        const auto* regeneration = std::get_if<RegenerateResource>(&event);
        checks.expect(regeneration && regeneration->position.x == next,
                      "requeued events keep FIFO order among equal deadlines");
        ++next;
    });
    checks.expect(next == static_cast<int>(World::adventure_resource_capacity) && events.has_room(WorldEvents::capacity),
                  "all scheduled events survived the full-queue pass");
}

void test_turn_overflow(TestChecks& checks)
{
    const Turn limit = std::numeric_limits<Turn>::max();
    Game rejected(42, limit - 9);
    checks.expect(rejected.move(Direction::North) == MoveResult::Moved, "move near the upper turn limit");
    checks.expect(rejected.gather().status == GatherStatus::TurnLimitReached && rejected.turn() == limit - 8
                      && !rejected.inventory().find(ItemId::Chamomile),
                  "an overflowing deadline rejects the entire gathering action");
    const auto* available = rejected.world().resource_at(chamomile);
    checks.expect(available && available->state == ResourceState::Available && available->regeneration_turn == 0,
                  "deadline rejection leaves the resource unscheduled and intact");

    Game exact(42, limit - 10);
    checks.expect(exact.move(Direction::North) == MoveResult::Moved && exact.gather().status == GatherStatus::Gathered,
                  "a deadline equal to the maximum turn is representable");
    for (int i = 0; i < 8; ++i) {
        checks.expect(waited(exact.wait()), "waiting can reach the final representable turn");
    }
    const auto* renewed = exact.world().resource_at(chamomile);
    checks.expect(exact.turn() == limit && renewed && renewed->state == ResourceState::Available,
                  "regeneration runs at the last representable turn");
    checks.expect(exact.wait() == WaitResult::TurnLimitReached && exact.move(Direction::South) == MoveResult::TurnLimitReached
                      && exact.gather().status == GatherStatus::TurnLimitReached && exact.turn() == limit,
                  "all time-advancing actions reject further turns without wrapping");
}

} // namespace

int run_resource_suite()
{
    TestChecks checks;
    test_catalogue(checks);
    test_generation(checks);
    test_gathering_and_regeneration(checks);
    test_blocking_resource(ResourceCategory::Tree, checks);
    test_blocking_resource(ResourceCategory::Rock, checks);
    test_history(checks);
    test_event_capacity(checks);
    test_turn_overflow(checks);
    return checks.finish("Resources and world events");
}
