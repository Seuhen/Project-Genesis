#ifndef GENESIS_GAME_EVENTS_HPP
#define GENESIS_GAME_EVENTS_HPP

#include "genesis/dsa/circular_queue.hpp"
#include "genesis/game/world.hpp"

#include <cstddef>
#include <exception>
#include <utility>
#include <variant>

namespace genesis::game {

struct TurnAdvanced {
    Turn turn = 0;
};

struct RegenerateResource {
    Position position;
    Turn turn; // Deadline, not the turn on which the resource was gathered.
    Region region = Region::Brackenvale;
};

using WorldEvent = std::variant<TurnAdvanced, RegenerateResource>;

class WorldEvents {
public:
    // At most one pending regeneration per node, plus the current turn event.
    static constexpr std::size_t capacity = World::adventure_resource_capacity + 1;

    bool has_room(std::size_t count) const noexcept
    {
        return count <= capacity - events_.size();
    }

    bool enqueue(const WorldEvent& event) noexcept
    {
        return events_.enqueue(event);
    }

    template <typename Visitor>
    void for_each_pending(Visitor visit) const
    {
        events_.for_each(visit);
    }

    // The handler must not throw or re-enter the queue. Future events return
    // to the back. This pass only visits entries present when it started.
    template <typename Handler>
    void process_due(Turn now, Handler handle)
    {
        for (std::size_t remaining = events_.size(); remaining > 0; --remaining) {
            WorldEvent event;
            if (!events_.dequeue(event)) {
                std::terminate(); // The initial count guarantees one entry per iteration.
            }
            const Turn deadline = std::visit([](const auto& payload) { return payload.turn; }, event);
            if (deadline <= now) {
                handle(std::as_const(event));
            } else if (!events_.enqueue(event)) {
                std::terminate(); // Dequeueing this entry freed the slot it needs.
            }
        }
    }

private:
    dsa::CircularQueue<WorldEvent, capacity> events_;
};

} // namespace genesis::game

#endif
