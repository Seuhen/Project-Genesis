#include "genesis/game/game.hpp"
#include "test_support.hpp"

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
using genesis::game::ItemStack;
using genesis::game::MoveAction;
using genesis::game::MoveResult;
using genesis::game::Position;
using genesis::game::Tile;
using genesis::game::Turn;
using genesis::game::TurnAdvanced;
using genesis::game::World;
using genesis::game::WorldEvent;
using genesis::game::WorldEvents;
using genesis::test::TestChecks;

void expect_position(TestChecks& checks, Position actual, Position expected, const char* message)
{
    checks.expect(actual.x == expected.x && actual.y == expected.y, message);
}

void expect_item(TestChecks& checks, const Inventory& inventory, ItemId id,
                 std::string_view name, int quantity, const char* message)
{
    const ItemStack* item = inventory.find(id);
    checks.expect(item && item->id == id && item->name == name && item->quantity == quantity, message);
}

void test_world(TestChecks& checks)
{
    static_assert(World::width == 40 && World::height == 20);
    const Game game;
    const World& world = game.world();
    checks.expect_value(world.tile_at({39, 19}), Tile::Grass, "last column and row exist");
    checks.expect(world.tile_at({40, 19}) == nullptr && world.tile_at({39, 20}) == nullptr,
                  "column and row beyond the map are rejected");
    checks.expect(world.tile_at({-1, 0}) == nullptr && world.tile_at({0, -1}) == nullptr,
                  "negative x and y coordinates are rejected");
    checks.expect_value(world.tile_at({16, 10}), Tile::Path, "the central crossing is a path");
    checks.expect_value(world.tile_at({4, 3}), Tile::Wall, "the settlement has perimeter walls");
    checks.expect_value(world.tile_at({1, 2}), Tile::Grass, "forest ground is separate from its resources");
    checks.expect_value(world.tile_at({34, 13}), Tile::Water, "the wilderness has a pond");
    checks.expect_value(world.tile_at({7, 5}), Tile::Building, "the settlement has buildings");
    checks.expect_value(world.tile_at({16, 3}), Tile::Door, "the north gate is a door");

    checks.expect(world.can_enter({15, 9}) && world.can_enter({16, 10}) && world.can_enter({16, 3}),
                  "garden grass, paths and doors are walkable");
    checks.expect(!world.can_enter({4, 3}) && !world.can_enter({34, 13}) && !world.can_enter({7, 5}),
                  "walls, water and buildings are impassable");
    expect_position(checks, game.player_position(), World::spawn, "the player starts at the spawn");
    checks.expect(world.can_enter(game.player_position()), "the spawn is on walkable terrain");
    checks.expect(game.turn() == 0, "a new game starts at turn zero");
}

void test_movement(TestChecks& checks)
{
    Game game;
    checks.expect(game.move(Direction::North) == MoveResult::Moved, "north move succeeds");
    expect_position(checks, game.player_position(), {16, 9}, "north decreases the row");
    checks.expect(game.turn() == 1, "north move advances one turn");
    checks.expect_value(game.world().tile_at(World::spawn), Tile::Path, "the player leaves no terrain mark");
    checks.expect(game.move(Direction::West) == MoveResult::Moved, "west move onto grass succeeds");
    expect_position(checks, game.player_position(), {15, 9}, "west decreases the column");
    checks.expect(game.turn() == 2, "west move advances one turn");
    checks.expect(game.move(Direction::South) == MoveResult::Moved, "south move succeeds");
    expect_position(checks, game.player_position(), {15, 10}, "south increases the row");
    checks.expect(game.turn() == 3, "south move advances one turn");
    checks.expect(game.move(Direction::East) == MoveResult::Moved, "east move succeeds");
    expect_position(checks, game.player_position(), World::spawn, "east increases the column");
    checks.expect(game.turn() == 4, "east move advances one turn");
}

void test_collisions(TestChecks& checks)
{
    Game edge;
    for (int x = World::spawn.x - 1; x >= 0; --x) {
        checks.expect(edge.move(Direction::West) == MoveResult::Moved, "walk through the gate to the edge");
        expect_position(checks, edge.player_position(), {x, 10}, "each step follows the road");
    }
    checks.expect(edge.move(Direction::West) == MoveResult::OutsideMap, "movement beyond x = 0 is rejected");
    expect_position(checks, edge.player_position(), {0, 10}, "boundary rejection preserves position");
    checks.expect(edge.turn() == 16, "boundary rejection does not advance time");

    Game wall;
    for (int y = World::spawn.y - 1; y >= 4; --y) {
        checks.expect(wall.move(Direction::North) == MoveResult::Moved, "approach the north wall");
    }
    checks.expect(wall.move(Direction::West) == MoveResult::Moved, "step beside the gate");
    checks.expect(wall.move(Direction::North) == MoveResult::BlockedTerrain, "a wall blocks movement");
    expect_position(checks, wall.player_position(), {15, 4}, "collision preserves position");
    checks.expect(wall.turn() == 7, "collision does not advance time");
    checks.expect(wall.move(static_cast<Direction>(99)) == MoveResult::InvalidDirection,
                  "an invalid direction is rejected");
    checks.expect(wall.turn() == 7, "an invalid direction does not advance time");
    int recorded = 0;
    wall.visit_history([&](const ActionRecord&) { ++recorded; });
    checks.expect(recorded == 7, "rejected moves are not recorded");
}

void test_inventory(TestChecks& checks)
{
    const Game game;
    int starting_stacks = 0;
    game.inventory().for_each([&](const ItemStack&) { ++starting_stacks; });
    checks.expect(starting_stacks == 0, "new players gather their own crafting materials");

    Inventory inventory;
    checks.expect(inventory.find(ItemId::Bread) == nullptr, "missing item lookup returns null");
    checks.expect(inventory.add(ItemId::Bread, 2) && inventory.add(ItemId::Bread, 3),
                  "adding the same item twice succeeds");
    expect_item(checks, inventory, ItemId::Bread, "Bread", 5, "quantities stack by identifier");
    int entries = 0;
    inventory.for_each([&](const ItemStack&) { ++entries; });
    checks.expect(entries == 1, "stacking does not add a linked-list entry");

    checks.expect(!inventory.add(ItemId::Bread, 0) && !inventory.add(ItemId::Bread, -1),
                  "zero and negative additions are rejected");
    checks.expect(!inventory.remove(ItemId::Bread, 0) && !inventory.remove(ItemId::Bread, -1),
                  "zero and negative removals are rejected");
    checks.expect(!inventory.remove(ItemId::Bread, 6), "insufficient quantity is rejected");
    checks.expect(!inventory.remove(ItemId::Wood, 1), "removing an absent item is rejected");
    checks.expect(!inventory.add(static_cast<ItemId>(99), 1), "unknown identifiers are rejected");
    expect_item(checks, inventory, ItemId::Bread, "Bread", 5, "invalid operations preserve quantity");

    checks.expect(inventory.remove(ItemId::Bread, 2), "partial removal succeeds");
    expect_item(checks, inventory, ItemId::Bread, "Bread", 3, "partial removal reduces quantity");
    checks.expect(inventory.remove(ItemId::Bread, 3), "exact removal succeeds");
    checks.expect(inventory.find(ItemId::Bread) == nullptr, "zero quantity erases the list entry");
    checks.expect(inventory.add(ItemId::Bread, 1), "an erased item can be added again");

    const int max_quantity = std::numeric_limits<int>::max();
    checks.expect(inventory.add(ItemId::Stone, max_quantity - 1)
                      && inventory.add(ItemId::Stone, 1), "the maximum representable quantity is allowed");
    checks.expect(!inventory.add(ItemId::Stone, 1), "an overflowing addition is rejected");
    expect_item(checks, inventory, ItemId::Stone, "Stone", max_quantity, "overflow preserves quantity");
}

void test_informational_views(TestChecks& checks)
{
    Game game;
    checks.expect(game.move(Direction::East) == MoveResult::Moved
                      && game.gather(Direction::North).status == GatherStatus::Gathered,
                  "move and gather before opening views");
    const Game& view = game;
    int items = 0;
    view.inventory().for_each([&](const ItemStack&) { ++items; });
    checks.expect(items == 1, "inventory view traverses the gathered entry");
    int actions = 0;
    view.visit_history([&](const ActionRecord& action) {
        ++actions;
        const auto* move = std::get_if<MoveAction>(&action.detail);
        if (action.turn == 2) {
            checks.expect(std::holds_alternative<GatherAction>(action.detail), "history shows gathering first");
        } else {
            checks.expect(action.turn == 1 && move && move->direction == Direction::East, "history shows the move");
        }
        if (move) {
            expect_position(checks, move->from, World::spawn, "history stores the starting position");
            expect_position(checks, move->to, {17, 10}, "history stores the destination");
        }
    });
    checks.expect(actions == 2, "history view sees both actions");
    checks.expect(game.turn() == 2, "inventory and history views do not advance turns");
    expect_position(checks, game.player_position(), {17, 10}, "views do not move the player");
}

void test_history_capacity(TestChecks& checks)
{
    static_assert(Game::history_capacity == 64);
    Game game;
    for (int step = 1; step <= Game::history_capacity + 2; ++step) {
        const auto direction = step % 2 == 1 ? Direction::East : Direction::West;
        checks.expect(game.move(direction) == MoveResult::Moved, "movement still succeeds after history fills");
    }
    checks.expect(game.turn() == 66, "moves still advance time after history fills");
    expect_position(checks, game.player_position(), World::spawn, "moves still change position after history fills");

    for (int visit = 0; visit < 2; ++visit) {
        int expected_turn = 66;
        game.visit_history([&](const ActionRecord& action) {
            checks.expect(expected_turn >= 3 && action.turn == static_cast<Turn>(expected_turn),
                          "history shows the latest 64 moves in newest-first order");
            --expected_turn;
        });
        checks.expect(expected_turn == 2, "history viewing preserves all retained records");
    }
    checks.expect(game.turn() == 66, "repeated history views do not advance time");
}

void test_fifo_events(TestChecks& checks)
{
    static_assert(WorldEvents::capacity == World::adventure_resource_capacity + 1);
    WorldEvents events;
    for (Turn value = WorldEvents::capacity; value > 0; --value) {
        checks.expect(events.enqueue(TurnAdvanced{value}), "queue a turn event");
    }
    checks.expect(!events.enqueue(TurnAdvanced{100}), "a full event queue explicitly rejects another event");
    Turn expected_turn = WorldEvents::capacity;
    events.process_due(WorldEvents::capacity, [&](const WorldEvent& event) {
        checks.expect(expected_turn > 0 && std::get<TurnAdvanced>(event).turn == expected_turn,
                      "events are processed in insertion order");
        --expected_turn;
    });
    checks.expect(expected_turn == 0, "the event handler receives all accepted events");
    events.process_due(100, [&](const WorldEvent&) { checks.expect(false, "a drained queue is empty"); });
    checks.expect(events.enqueue(TurnAdvanced{101}), "queue an event after processing the backlog");
    int handled = 0;
    events.process_due(101, [&](const WorldEvent& event) {
        checks.expect(std::get<TurnAdvanced>(event).turn == 101, "the reused queue processes the new event");
        ++handled;
    });
    checks.expect(handled == 1, "the new event is delivered exactly once");
}

} // namespace

int run_game_suite()
{
    TestChecks checks;
    test_world(checks);
    test_movement(checks);
    test_collisions(checks);
    test_inventory(checks);
    test_informational_views(checks);
    test_history_capacity(checks);
    test_fifo_events(checks);
    return checks.finish("Game logic");
}
