#ifndef GENESIS_GAME_ROUTE_PLAN_HPP
#define GENESIS_GAME_ROUTE_PLAN_HPP

#include "genesis/game/game.hpp"

namespace genesis::game {

enum class Destination { Ground, Gather, Interact };
enum class TravelStep { Moved, Arrived, Crossed, Interrupted };

// Presentation-independent route controller; Game validates and commits each step.
class RoutePlan {
public:
    bool begin(const Game& game, Position tile, Destination action) noexcept;
    TravelStep step(Game& game) noexcept;
    void cancel() noexcept { route_.length = 0; next_ = 0; }
    bool active() const noexcept { return route_.length != 0; }
    const WorldRoute& route() const noexcept { return route_; }
    std::size_t next() const noexcept { return next_; }
    Position target() const noexcept { return target_; }
    Destination action() const noexcept { return action_; }
    MoveResult last_move() const noexcept { return last_move_; }

private:
    WorldRoute route_;
    std::size_t next_ = 0;
    Region region_ = Region::Brackenvale;
    Position target_{};
    Destination action_ = Destination::Ground;
    MoveResult last_move_ = MoveResult::InvalidDirection;
};

} // namespace genesis::game

#endif
