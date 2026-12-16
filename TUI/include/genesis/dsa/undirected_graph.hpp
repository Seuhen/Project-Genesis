#ifndef GENESIS_DSA_UNDIRECTED_GRAPH_HPP
#define GENESIS_DSA_UNDIRECTED_GRAPH_HPP

#include <cstddef>
#include <limits>

namespace genesis::dsa {

enum class ConnectionResult { Added, AlreadyConnected, InvalidVertex, SelfLoop, Full };

// A simple unweighted graph. Each undirected connection uses two pool entries.
// Heads and next links are indices, so the graph owns all its storage by value.
template <std::size_t VertexCapacity, std::size_t EdgeCapacity>
class UndirectedGraph {
    static_assert(VertexCapacity > 0 && VertexCapacity <= std::numeric_limits<int>::max(),
                  "Vertex IDs must fit in int");
    static_assert(EdgeCapacity <= std::numeric_limits<int>::max() / 2,
                  "Both adjacency entries per edge must fit in the index range");

public:
    static constexpr int invalid_vertex = -1;

    int add_vertex() noexcept
    {
        if (vertex_count_ == VertexCapacity) {
            return invalid_vertex;
        }
        const auto vertex = static_cast<int>(vertex_count_);
        heads_[vertex] = end_of_list;
        ++vertex_count_;
        return vertex;
    }

    bool valid_vertex(int vertex) const noexcept
    {
        // add_vertex keeps vertex_count_ at or below VertexCapacity, so both
        // bounds agree. The explicit capacity check also lets the optimiser
        // prove that every valid ID can index heads_ in Release builds.
        return vertex >= 0 && static_cast<std::size_t>(vertex) < VertexCapacity
            && static_cast<std::size_t>(vertex) < vertex_count_;
    }

    std::size_t vertex_count() const noexcept
    {
        return vertex_count_;
    }

    std::size_t edge_count() const noexcept
    {
        return edge_count_;
    }

    // O(degree(from)). Rejection leaves both lists unchanged. Reversed
    // arguments also count as a duplicate of an existing connection.
    ConnectionResult connect(int from, int to) noexcept
    {
        if (!valid_vertex(from) || !valid_vertex(to)) {
            return ConnectionResult::InvalidVertex;
        }
        if (from == to) {
            return ConnectionResult::SelfLoop;
        }
        for (int edge = heads_[from]; edge != end_of_list; edge = adjacency_[edge].next) {
            if (adjacency_[edge].neighbor == to) {
                return ConnectionResult::AlreadyConnected;
            }
        }
        if (edge_count_ == EdgeCapacity) {
            return ConnectionResult::Full;
        }

        const auto first_entry = static_cast<int>(2 * edge_count_);
        prepend(from, to, first_entry);
        prepend(to, from, first_entry + 1);
        ++edge_count_;
        return ConnectionResult::Added;
    }

    // An invalid vertex returns false without calling the visitor. A valid
    // vertex enumerates neighbors newest connection first, in O(degree(vertex)).
    // The visitor must not change the graph during traversal.
    template <typename Visitor>
    bool for_each_neighbor(int vertex, Visitor visit) const
    {
        if (!valid_vertex(vertex)) {
            return false;
        }
        for (int edge = heads_[vertex]; edge != end_of_list; edge = adjacency_[edge].next) {
            visit(adjacency_[edge].neighbor);
        }
        return true;
    }

private:
    struct AdjacencyEntry {
        int neighbor;
        int next;
    };

    void prepend(int from, int to, int entry) noexcept
    {
        adjacency_[entry] = {to, heads_[from]};
        heads_[from] = entry;
    }

    static constexpr int end_of_list = -1;
    int heads_[VertexCapacity]{};
    // A zero-edge graph still needs a legal native array declaration.
    AdjacencyEntry adjacency_[EdgeCapacity == 0 ? 1 : 2 * EdgeCapacity]{};
    std::size_t vertex_count_ = 0;
    std::size_t edge_count_ = 0;
};

} // namespace genesis::dsa

#endif
