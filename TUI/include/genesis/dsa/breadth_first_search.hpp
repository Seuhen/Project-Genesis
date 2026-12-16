#ifndef GENESIS_DSA_BREADTH_FIRST_SEARCH_HPP
#define GENESIS_DSA_BREADTH_FIRST_SEARCH_HPP

#include "genesis/dsa/circular_queue.hpp"
#include "genesis/dsa/undirected_graph.hpp"

#include <cstddef>

namespace genesis::dsa {

enum class SearchResult { Found, InvalidVertex, Unreachable, InsufficientCapacity };

template <std::size_t Capacity>
struct VertexRoute {
    static_assert(Capacity > 0, "A route must have room for at least one vertex");

    int vertices[Capacity]{};
    std::size_t length = 0;
};

// Reusable search workspace. The frontier can hold every graph vertex, and
// each vertex is queued at most once. Do not share it between concurrent queries.
template <std::size_t VertexCapacity>
class BreadthFirstSearch {
public:
    template <std::size_t EdgeCapacity>
    SearchResult reachable(const UndirectedGraph<VertexCapacity, EdgeCapacity>& graph,
                           int start, int destination) noexcept
    {
        return search(graph, start, destination, [](int) { return true; });
    }

    // A successful route includes both endpoints. On failure length is zero;
    // a short buffer never receives a partial route.
    template <std::size_t EdgeCapacity, std::size_t RouteCapacity>
    SearchResult shortest_path(const UndirectedGraph<VertexCapacity, EdgeCapacity>& graph,
                               int start, int destination, VertexRoute<RouteCapacity>& route) noexcept
    {
        return shortest_path(graph, start, destination, route, [](int) { return true; });
    }

    // A query may exclude destinations that trigger a transition when entered.
    template <std::size_t EdgeCapacity, std::size_t RouteCapacity, typename Enter>
    SearchResult shortest_path(const UndirectedGraph<VertexCapacity, EdgeCapacity>& graph,
                               int start, int destination, VertexRoute<RouteCapacity>& route, Enter enter) noexcept
    {
        route.length = 0;
        const SearchResult result = search(graph, start, destination, enter);
        if (result != SearchResult::Found) {
            return result;
        }

        // Count first, then follow the same parent chain while writing backward
        // into the output so the caller sees start-to-destination order.
        std::size_t length = 0;
        for (int vertex = destination; vertex != no_parent; vertex = parents_[vertex]) {
            ++length;
        }
        if (length > RouteCapacity) {
            return SearchResult::InsufficientCapacity;
        }
        std::size_t index = length;
        for (int vertex = destination; vertex != no_parent; vertex = parents_[vertex]) {
            route.vertices[--index] = vertex;
        }
        route.length = length;
        return SearchResult::Found;
    }

private:
    template <std::size_t EdgeCapacity, typename Enter>
    SearchResult search(const UndirectedGraph<VertexCapacity, EdgeCapacity>& graph,
                        int start, int destination, Enter enter) noexcept
    {
        if (!graph.valid_vertex(start) || !graph.valid_vertex(destination)) {
            return SearchResult::InvalidVertex;
        }
        parents_[start] = no_parent;
        if (start == destination) {
            return SearchResult::Found;
        }

        frontier_.clear();
        for (std::size_t vertex = 0; vertex < graph.vertex_count(); ++vertex) {
            visited_[vertex] = false;
        }
        if (!frontier_.enqueue(start)) {
            return SearchResult::InsufficientCapacity;
        }
        visited_[start] = true;

        int current;
        while (frontier_.dequeue(current)) {
            if (current == destination) {
                return SearchResult::Found;
            }
            bool has_room = true;
            graph.for_each_neighbor(current, [&](int neighbor) {
                if (!has_room || visited_[neighbor] || !enter(neighbor)) {
                    return;
                }
                has_room = frontier_.enqueue(neighbor);
                if (has_room) {
                    // Discover on enqueue, not on dequeue, so cycles and
                    // shared neighbors cannot put duplicates in the frontier.
                    visited_[neighbor] = true;
                    parents_[neighbor] = current;
                }
            });
            if (!has_room) {
                return SearchResult::InsufficientCapacity;
            }
        }
        return SearchResult::Unreachable;
    }

    static constexpr int no_parent = -1;
    bool visited_[VertexCapacity]{};
    int parents_[VertexCapacity]{};
    CircularQueue<int, VertexCapacity> frontier_;
};

} // namespace genesis::dsa

#endif
