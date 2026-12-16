// Manually implemented undirected graph (adjacency lists) with breadth-first search.
#pragma once
#include "dynarray.hpp"
#include "queue.hpp"
namespace ds {
class Graph {
public:
    struct Edge { int to; Edge* next; };
    Graph() {}
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;
    ~Graph() { reset(); }
    void reset() {
        for (int i = 0; i < adj_.size(); ++i) { Edge* e = adj_[i]; while (e) { Edge* nx = e->next; delete e; e = nx; } }
        adj_.clear();
    }
    int addNode() { adj_.push_back(nullptr); return adj_.size() - 1; }
    void addEdge(int a, int b) { adj_[a] = new Edge{b, adj_[a]}; adj_[b] = new Edge{a, adj_[b]}; }
    int size() const { return adj_.size(); }
    const Edge* neighbors(int u) const { return adj_[u]; }
    int degree(int u) const { int c = 0; for (const Edge* e = adj_[u]; e; e = e->next) ++c; return c; }
    // Shortest path (fewest hops) from s to g. `order` receives the visit order (for the DSA inspector).
    bool bfs(int s, int g, DynArray<int>& path, DynArray<int>* order = nullptr) const {
        path.clear(); if (order) order->clear();
        int n = size();
        if (s < 0 || g < 0 || s >= n || g >= n) return false;
        int* parent = new int[n]; bool* seen = new bool[n];
        for (int i = 0; i < n; ++i) { parent[i] = -1; seen[i] = false; }
        Queue<int> q; q.enqueue(s); seen[s] = true;
        bool found = false;
        while (!q.empty()) {
            int u = 0; q.dequeue(u);
            if (order) order->push_back(u);
            if (u == g) { found = true; break; }
            for (const Edge* e = adj_[u]; e; e = e->next)
                if (!seen[e->to]) { seen[e->to] = true; parent[e->to] = u; q.enqueue(e->to); }
        }
        if (found) {
            DynArray<int> rev;
            for (int v = g; v != -1; v = parent[v]) rev.push_back(v);
            for (int i = rev.size() - 1; i >= 0; --i) path.push_back(rev[i]);
        }
        delete[] parent; delete[] seen;
        return found;
    }
private:
    DynArray<Edge*> adj_;
};
}
