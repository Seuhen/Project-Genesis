#include "genesis/game/route_plan.hpp"

namespace genesis::game {

bool RoutePlan::begin(const Game& game, Position tile, Destination action) noexcept
{
    cancel();
    if (!game.world().tile_at(tile)) return false;
    region_ = game.region();
    target_ = tile;
    action_ = action;
    const auto start = game.player_position();
    const auto avoid = game.adventure() ? region_ : Region::Count;
    if (action == Destination::Ground) {
        game.navigation().find_route(start, tile, route_, avoid);
    } else if (action == Destination::Interact && start == tile) {
        route_.positions[0] = start;
        route_.length = 1;
    } else {
        constexpr Position offsets[] = {{0, -1}, {-1, 0}, {0, 1}, {1, 0}};
        WorldRoute candidate;
        for (const auto offset : offsets) {
            const Position adjacent{tile.x + offset.x, tile.y + offset.y};
            if ((game.passage_at(adjacent) && !(adjacent == start))
                || !game.navigation().find_route(start, adjacent, candidate, avoid)) continue;
            if (!route_.length || candidate.length < route_.length) route_ = candidate;
        }
    }
    if (route_.length) next_ = 1;
    return active();
}

TravelStep RoutePlan::step(Game& game) noexcept
{
    last_move_ = MoveResult::InvalidDirection;
    if (!active() || game.region() != region_ || !(game.player_position() == route_.positions[next_ - 1])) {
        cancel();
        return TravelStep::Interrupted;
    }
    if (next_ == route_.length) {
        cancel();
        return TravelStep::Arrived;
    }
    const auto from = game.player_position();
    const auto to = route_.positions[next_];
    const auto direction = to.x > from.x ? Direction::East : to.x < from.x ? Direction::West
        : to.y > from.y ? Direction::South : Direction::North;
    last_move_ = game.move(direction);
    if (last_move_ != MoveResult::Moved) {
        cancel();
        return TravelStep::Interrupted;
    }
    if (game.region() != region_) {
        cancel();
        return TravelStep::Crossed;
    }
    ++next_;
    return TravelStep::Moved;
}

} // namespace genesis::game
