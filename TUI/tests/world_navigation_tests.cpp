#include "genesis/game/game.hpp"
#include "test_support.hpp"

#include <cstddef>

namespace {

using genesis::game::Direction;
using genesis::game::Game;
using genesis::game::MoveResult;
using genesis::game::Position;
using genesis::game::World;
using genesis::game::WorldRoute;
using genesis::test::TestChecks;

bool same_position(Position first, Position second)
{
    return first.x == second.x && first.y == second.y;
}

void test_mapping_and_connections(TestChecks& checks)
{
    const Game game;
    const auto& world = game.world();
    const auto& navigation = game.navigation();
    WorldRoute route;
    constexpr Position steps[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

    for (int y = 0; y < World::height; ++y) {
        for (int x = 0; x < World::width; ++x) {
            const Position from{x, y};
            const bool walkable = world.can_enter(from);
            checks.expect(navigation.find_route(from, from, route) == walkable,
                          "only walkable tiles have vertices");
            if (!walkable) {
                checks.expect(route.length == 0, "blocked tiles return no route");
                continue;
            }
            checks.expect(route.length == 1 && same_position(route.positions[0], from),
                          "each walkable position round-trips through its own vertex");
            for (const Position step : steps) {
                const Position to{x + step.x, y + step.y};
                const bool neighbor_walkable = world.can_enter(to);
                checks.expect(navigation.find_route(from, to, route) == neighbor_walkable,
                              "orthogonal connections agree with terrain and boundary checks");
                if (neighbor_walkable) {
                    checks.expect(route.length == 2 && same_position(route.positions[0], from)
                                      && same_position(route.positions[1], to),
                                  "a walkable neighbor is one move away");
                } else {
                    checks.expect(route.length == 0, "the edge cannot lead off-map or into a blocked tile");
                }
            }
        }
    }
    checks.expect(!navigation.find_route({-1, 10}, World::west_gate, route) && route.length == 0,
                  "an out-of-bounds source is rejected");
    checks.expect(!navigation.find_route(World::spawn, {16, World::height}, route) && route.length == 0,
                  "an out-of-bounds destination is rejected");
    checks.expect(navigation.find_route(World::spawn, {17, 9}, route) && route.length == 3,
                  "diagonally adjacent walkable tiles require two moves");
}

void expect_walkable_path(TestChecks& checks, const World& world, const WorldRoute& route,
                          Position start, Position destination)
{
    if (route.length == 0 || route.length > WorldRoute::capacity) {
        checks.expect(false, "a successful route has a valid length");
        return;
    }
    checks.expect(same_position(route.positions[0], start)
                      && same_position(route.positions[route.length - 1], destination),
                  "the returned positions include the requested endpoints");
    for (std::size_t index = 0; index < route.length; ++index) {
        const Position position = route.positions[index];
        checks.expect(world.can_enter(position), "each path cell is walkable and in bounds");
        if (index > 0) {
            const Position previous = route.positions[index - 1];
            const int dx = position.x - previous.x;
            const int dy = position.y - previous.y;
            checks.expect((dx == 0 && (dy == -1 || dy == 1)) || (dy == 0 && (dx == -1 || dx == 1)),
                          "every route step is orthogonal and adjacent");
        }
    }
}

void test_gate_routes(TestChecks& checks)
{
    const Game game;
    const auto& navigation = game.navigation();
    WorldRoute route;
    constexpr Position east_gate{28, 10};
    constexpr Position north_gate{16, 3};
    constexpr Position south_gate{16, 16};
    checks.expect(navigation.find_route(World::west_gate, east_gate, route) && route.length == 25,
                  "west and east gates are 24 moves apart along the road");
    expect_walkable_path(checks, game.world(), route, World::west_gate, east_gate);
    checks.expect(navigation.find_route(east_gate, World::west_gate, route) && route.length == 25,
                  "the east-to-west route is also available");
    expect_walkable_path(checks, game.world(), route, east_gate, World::west_gate);
    checks.expect(navigation.find_route(north_gate, south_gate, route) && route.length == 14,
                  "north and south gates are 13 moves apart");
    expect_walkable_path(checks, game.world(), route, north_gate, south_gate);
    checks.expect(navigation.find_route(World::spawn, {30, 2}, route),
                  "the player can route around the wall into the surrounding land");
    expect_walkable_path(checks, game.world(), route, World::spawn, {30, 2});
}

void test_read_only_query(TestChecks& checks)
{
    Game game;
    checks.expect(game.move(Direction::West) == MoveResult::Moved, "move before asking for directions");
    const Position player = game.player_position();
    const auto turn = game.turn();
    WorldRoute route;
    checks.expect(game.navigation().find_route(player, World::west_gate, route) && route.length == 12,
                  "route starts at the player's current position");
    checks.expect(!game.navigation().find_route(player, {34, 13}, route) && route.length == 0,
                  "a water destination is rejected and the old route length is cleared");
    checks.expect(same_position(game.player_position(), player) && game.turn() == turn,
                  "successful and failed queries do not move the player or advance the turn");
    int actions = 0;
    game.visit_history([&](const auto&) { ++actions; });
    checks.expect(actions == 1, "navigation queries do not add movement history");
}

} // namespace

int run_world_navigation_suite()
{
    TestChecks checks;
    test_mapping_and_connections(checks);
    test_gate_routes(checks);
    test_read_only_query(checks);
    return checks.finish("World navigation");
}
