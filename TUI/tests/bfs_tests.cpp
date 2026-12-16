#include "genesis/dsa/breadth_first_search.hpp"
#include "test_support.hpp"

#include <cstddef>

namespace {

using genesis::dsa::BreadthFirstSearch;
using genesis::dsa::ConnectionResult;
using genesis::dsa::SearchResult;
using genesis::dsa::UndirectedGraph;
using genesis::dsa::VertexRoute;
using genesis::test::TestChecks;

void test_invalid_and_isolated(TestChecks& checks)
{
    UndirectedGraph<3, 0> graph;
    BreadthFirstSearch<3> search;
    VertexRoute<1> route;
    checks.expect(search.shortest_path(graph, 0, 0, route) == SearchResult::InvalidVertex
                      && route.length == 0,
                  "an endpoint is invalid even when both IDs are equal in an empty graph");
    checks.expect(graph.add_vertex() == 0 && graph.add_vertex() == 1, "add two isolated vertices");
    checks.expect(search.reachable(graph, -1, 0) == SearchResult::InvalidVertex
                      && search.reachable(graph, 0, 2) == SearchResult::InvalidVertex,
                  "negative or not-yet-added IDs are invalid");
    checks.expect(search.reachable(graph, 0, 1) == SearchResult::Unreachable,
                  "distinct isolated vertices are disconnected");
    checks.expect(search.reachable(graph, 1, 1) == SearchResult::Found, "an isolated vertex reaches itself");
    checks.expect(search.shortest_path(graph, 1, 1, route) == SearchResult::Found
                      && route.length == 1 && route.vertices[0] == 1,
                  "an identical endpoint route has one vertex and zero steps");
    checks.expect(search.shortest_path(graph, 0, 1, route) == SearchResult::Unreachable
                      && route.length == 0,
                  "an unreachable route clears the previous length");
}

void test_shortest_route(TestChecks& checks)
{
    UndirectedGraph<9, 9> graph;
    for (int vertex = 0; vertex < 9; ++vertex) {
        checks.expect(graph.add_vertex() == vertex, "add a vertex to the route fixture");
    }
    const int edges[][2] = {{0, 4}, {4, 5}, {5, 6}, {4, 3}, {3, 2}, {2, 1}, {1, 0}, {1, 4}, {7, 8}};
    for (const auto& edge : edges) {
        checks.expect(graph.connect(edge[0], edge[1]) == ConnectionResult::Added, "connect route fixture");
    }

    BreadthFirstSearch<9> search;
    VertexRoute<4> route;
    checks.expect(search.shortest_path(graph, 0, 6, route) == SearchResult::Found && route.length == 4,
                  "find the shortest path in a cyclic graph with alternatives");
    const int expected[] = {0, 4, 5, 6};
    for (std::size_t index = 0; index < 4; ++index) {
        checks.expect(route.vertices[index] == expected[index], "path is reconstructed from start to destination");
    }
    checks.expect(search.shortest_path(graph, 6, 0, route) == SearchResult::Found && route.length == 4,
                  "reuse the same workspace for the reverse path");
    for (std::size_t index = 0; index < 4; ++index) {
        checks.expect(route.vertices[index] == expected[3 - index], "undirected path reverses correctly");
    }
    checks.expect(search.reachable(graph, 0, 8) == SearchResult::Unreachable,
                  "BFS stops after exhausting the source component");
    checks.expect(search.reachable(graph, 7, 8) == SearchResult::Found,
                  "the disconnected component is internally reachable");

    VertexRoute<2> too_short;
    too_short.vertices[0] = 99;
    too_short.length = 1;
    checks.expect(search.shortest_path(graph, 0, 6, too_short) == SearchResult::InsufficientCapacity
                      && too_short.length == 0 && too_short.vertices[0] == 99,
                  "a short buffer returns failure without writing a partial route");
    checks.expect(search.shortest_path(graph, 0, 0, too_short) == SearchResult::Found
                      && too_short.length == 1 && too_short.vertices[0] == 0,
                  "reuse the buffer after a capacity failure");
}

void test_queue_frontier(TestChecks& checks)
{
    UndirectedGraph<8, 21> graph;
    for (int vertex = 0; vertex < 8; ++vertex) {
        checks.expect(graph.add_vertex() == vertex, "add a vertex to the dense fixture");
    }
    for (int from = 0; from < 7; ++from) {
        for (int to = from + 1; to < 7; ++to) {
            checks.expect(graph.connect(from, to) == ConnectionResult::Added, "connect dense cyclic component");
        }
    }
    BreadthFirstSearch<8> search;
    VertexRoute<2> route;
    checks.expect(search.reachable(graph, 0, 7) == SearchResult::Unreachable,
                  "dense cycles do not fill the circular frontier with repeated vertices");
    for (int destination = 1; destination < 7; ++destination) {
        checks.expect(search.shortest_path(graph, 0, destination, route) == SearchResult::Found
                          && route.length == 2 && route.vertices[0] == 0 && route.vertices[1] == destination,
                      "repeated queries reset the frontier and find each direct neighbor");
    }
}

} // namespace

int run_bfs_suite()
{
    TestChecks checks;
    test_invalid_and_isolated(checks);
    test_shortest_route(checks);
    test_queue_frontier(checks);
    return checks.finish("Breadth-first search");
}
