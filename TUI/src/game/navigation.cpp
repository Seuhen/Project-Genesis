#include "genesis/game/navigation.hpp"
#include "genesis/game/adventure.hpp"

#include <stdexcept>

namespace genesis::game {

WorldNavigation::WorldNavigation(const World& world)
{
    vertices_.fill(Graph::invalid_vertex);
    for (int y = 0; y < World::height; ++y) {
        for (int x = 0; x < World::width; ++x) {
            if (!world.can_enter({x, y})) {
                continue;
            }
            const int vertex = graph_.add_vertex();
            if (vertex == Graph::invalid_vertex) {
                throw std::logic_error("World navigation vertex capacity exceeded");
            }
            vertices_.set(y, x, vertex);
            positions_[vertex] = {x, y};
        }
    }

    // Only look east and south; each undirected connection covers both ways.
    constexpr Position next_steps[] = {{1, 0}, {0, 1}};
    for (int y = 0; y < World::height; ++y) {
        for (int x = 0; x < World::width; ++x) {
            const int from = vertex_at({x, y});
            if (from == Graph::invalid_vertex) {
                continue;
            }
            for (const Position step : next_steps) {
                const int to = vertex_at({x + step.x, y + step.y});
                if (to != Graph::invalid_vertex && graph_.connect(from, to) != dsa::ConnectionResult::Added) {
                    throw std::logic_error("Could not connect adjacent walkable tiles");
                }
            }
        }
    }
}

int WorldNavigation::vertex_at(Position position) const noexcept
{
    const int* vertex = vertices_.get(position.y, position.x);
    return vertex ? *vertex : Graph::invalid_vertex;
}

bool WorldNavigation::find_route(Position start, Position destination, WorldRoute& route, Region avoid_other_passages) const noexcept
{
    route.length = 0;
    dsa::VertexRoute<vertex_capacity> vertices;
    const auto result = search_.shortest_path(graph_, vertex_at(start), vertex_at(destination), vertices, [&](int vertex) {
        const auto position = positions_[vertex];
        return avoid_other_passages == Region::Count || position == destination || !find_passage(avoid_other_passages, position);
    });
    if (result != dsa::SearchResult::Found) {
        return false;
    }

    for (std::size_t index = 0; index < vertices.length; ++index) {
        route.positions[index] = positions_[vertices.vertices[index]];
    }
    route.length = vertices.length;
    return true;
}

} // namespace genesis::game
