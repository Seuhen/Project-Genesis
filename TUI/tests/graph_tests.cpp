#include "genesis/dsa/undirected_graph.hpp"
#include "test_support.hpp"

namespace {

using genesis::dsa::ConnectionResult;
using genesis::dsa::UndirectedGraph;
using genesis::test::TestChecks;

void test_empty_and_isolated(TestChecks& checks)
{
    UndirectedGraph<2, 0> graph;
    const auto unexpected = [&](int) { checks.expect(false, "no neighbor should be visited"); };
    checks.expect(graph.vertex_count() == 0 && graph.edge_count() == 0, "graph starts empty");
    checks.expect(!graph.for_each_neighbor(0, unexpected), "empty graph rejects a vertex lookup");
    checks.expect(graph.connect(0, 1) == ConnectionResult::InvalidVertex, "empty graph rejects an edge");
    checks.expect(graph.add_vertex() == 0 && graph.add_vertex() == 1, "add two isolated vertices");
    checks.expect(graph.for_each_neighbor(0, unexpected), "a valid isolated vertex has an empty list");
    checks.expect(graph.for_each_neighbor(1, unexpected), "both vertices are isolated");
    checks.expect(graph.connect(0, 1) == ConnectionResult::Full && graph.edge_count() == 0,
                  "zero edge capacity rejects a connection without changing the graph");
    checks.expect(graph.add_vertex() == decltype(graph)::invalid_vertex && graph.vertex_count() == 2,
                  "the vertex bound is exact");
}

void test_connections(TestChecks& checks)
{
    UndirectedGraph<4, 2> graph;
    for (int vertex = 0; vertex < 4; ++vertex) {
        checks.expect(graph.add_vertex() == vertex, "vertex IDs are consecutive");
    }
    checks.expect(!graph.valid_vertex(-1) && !graph.valid_vertex(4), "invalid IDs are rejected");
    checks.expect(graph.connect(-1, 1) == ConnectionResult::InvalidVertex
                      && graph.connect(0, 4) == ConnectionResult::InvalidVertex,
                  "invalid endpoints cannot be connected");
    checks.expect(graph.connect(0, 0) == ConnectionResult::SelfLoop, "self-loops are rejected");
    checks.expect(graph.edge_count() == 0, "invalid connections do not consume capacity");

    checks.expect(graph.connect(0, 1) == ConnectionResult::Added, "add first connection");
    checks.expect(graph.connect(0, 2) == ConnectionResult::Added, "add second connection");
    checks.expect(graph.edge_count() == 2, "count logical edges once each");
    checks.expect(graph.connect(0, 1) == ConnectionResult::AlreadyConnected
                      && graph.connect(2, 0) == ConnectionResult::AlreadyConnected,
                  "duplicates in either direction are rejected even when full");
    checks.expect(graph.connect(2, 3) == ConnectionResult::Full, "the edge bound is exact");
    checks.expect(graph.edge_count() == 2, "a failed insertion leaves the edge count alone");

    int expected = 2;
    const auto& view = graph;
    checks.expect(view.for_each_neighbor(0, [&](int neighbor) {
        checks.expect(neighbor == expected, "list enumerates neighbors newest connection first");
        --expected;
    }), "lookup a valid vertex");
    checks.expect(expected == 0, "only two neighbors were visited");
    for (int vertex = 1; vertex <= 2; ++vertex) {
        int count = 0;
        checks.expect(view.for_each_neighbor(vertex, [&](int neighbor) {
            checks.expect(neighbor == 0, "every edge has a reciprocal adjacency entry");
            ++count;
        }), "lookup the reciprocal list");
        checks.expect(count == 1, "duplicate or failed insertions did not add reciprocal entries");
    }
    const auto unexpected = [&](int) { checks.expect(false, "no neighbor should be visited"); };
    checks.expect(view.for_each_neighbor(3, unexpected), "the full graph did not half-add an edge");
    checks.expect(!view.for_each_neighbor(-1, unexpected), "invalid lookup does not call the visitor");
}

} // namespace

int run_graph_suite()
{
    TestChecks checks;
    test_empty_and_isolated(checks);
    test_connections(checks);
    return checks.finish("Undirected graph");
}
