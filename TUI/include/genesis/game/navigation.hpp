#ifndef GENESIS_GAME_NAVIGATION_HPP
#define GENESIS_GAME_NAVIGATION_HPP

#include "genesis/dsa/breadth_first_search.hpp"
#include "genesis/game/world.hpp"

#include <cstddef>

namespace genesis::game {

struct WorldRoute {
    static constexpr std::size_t capacity = World::width * World::height;

    Position positions[capacity]{};
    std::size_t length = 0;
};

// A snapshot of the world's walkable topology. Rebuild it if walkability changes.
class WorldNavigation {
public:
    explicit WorldNavigation(const World& world);

    // Both endpoints are included on success. On failure, length is zero.
    // The query changes only internal scratch storage, not the world or player.
    bool find_route(Position start, Position destination, WorldRoute& route,
                    Region avoid_other_passages = Region::Count) const noexcept;
    int vertex_at(Position position) const noexcept;

    std::size_t vertex_count() const noexcept { return graph_.vertex_count(); }
    std::size_t edge_count() const noexcept { return graph_.edge_count(); }

    template <typename Visitor>
    void visit_neighbors(Position position, Visitor visit) const
    {
        graph_.for_each_neighbor(vertex_at(position), [&](int vertex) {
            visit(vertex, positions_[vertex]);
        });
    }

private:
    static constexpr std::size_t vertex_capacity = WorldRoute::capacity;
    // At most one east edge and one south edge per tile, excluding the boundaries.
    static constexpr std::size_t edge_capacity =
        World::height * (World::width - 1) + World::width * (World::height - 1);
    using Graph = dsa::UndirectedGraph<vertex_capacity, edge_capacity>;

    Graph graph_;
    dsa::Array2D<int, World::height, World::width> vertices_;
    Position positions_[vertex_capacity]{};
    mutable dsa::BreadthFirstSearch<vertex_capacity> search_;
};

} // namespace genesis::game

#endif
