// include/containers/GraphAlgorithms.hpp
#pragma once

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <unordered_map>
#include <vector>

#include "core/containers/Graph.hpp"

namespace containers {

template <typename E>
struct PathResult {
    std::vector<int> vertices;   // вершины пути от from до to
    std::vector<E> edges;        // полезная нагрузка рёбер пути (например, Route*)
    double cost = 0.0;           // суммарный вес
    bool found = false;
};

namespace detail {
template <typename V, typename E>
PathResult<E> restore(const Graph<V, E>&, int from, int to,
                      const std::unordered_map<int, int>& prev,
                      const std::unordered_map<int, E>& prevEdge, double cost) {
    PathResult<E> res;
    res.found = true;
    res.cost = cost;
    for (int cur = to; cur != from; cur = prev.at(cur)) {
        res.vertices.push_back(cur);
        res.edges.push_back(prevEdge.at(cur));
    }
    res.vertices.push_back(from);
    std::reverse(res.vertices.begin(), res.vertices.end());
    std::reverse(res.edges.begin(), res.edges.end());
    return res;
}
} // namespace detail

// Поиск в ширину: путь с минимумом рёбер (пересадок)
template <typename V, typename E>
PathResult<E> bfsPath(const Graph<V, E>& g, int from, int to) {
    if (!g.hasVertex(from) || !g.hasVertex(to)) {
        throw core::StorageException("Вершина не найдена",
                                     core::ErrorCode::VertexNotFound, "bfsPath");
    }
    std::unordered_map<int, int> prev;
    std::unordered_map<int, E> prevEdge;
    std::unordered_map<int, bool> seen{{from, true}};
    std::queue<int> q;
    q.push(from);
    double hops = 0;

    while (!q.empty()) {
        int cur = q.front();
        q.pop();
        if (cur == to) {
            hops = 0;
            for (int v = to; v != from; v = prev.at(v)) hops += 1;
            return detail::restore(g, from, to, prev, prevEdge, hops);
        }
        for (const auto& e : g.edgesFrom(cur)) {
            if (seen[e.to]) continue;
            seen[e.to] = true;
            prev[e.to] = cur;
            prevEdge.emplace(e.to, e.data);
            q.push(e.to);
        }
    }
    return {};
}

// Дейкстра: путь с минимальной суммой весов, вес берётся из ребра
template <typename V, typename E>
PathResult<E> dijkstra(const Graph<V, E>& g, int from, int to) {
    if (!g.hasVertex(from) || !g.hasVertex(to)) {
        throw core::StorageException("Вершина не найдена",
                                     core::ErrorCode::VertexNotFound, "dijkstra");
    }
    constexpr double inf = std::numeric_limits<double>::infinity();
    std::unordered_map<int, double> dist;
    std::unordered_map<int, int> prev;
    std::unordered_map<int, E> prevEdge;
    for (auto it = g.begin(); it != g.end(); ++it) dist[it.id()] = inf;
    dist[from] = 0.0;

    using Item = std::pair<double, int>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pq;
    pq.push({0.0, from});

    while (!pq.empty()) {
        auto [d, cur] = pq.top();
        pq.pop();
        if (d > dist[cur]) continue;
        if (cur == to) break;
        for (const auto& e : g.edgesFrom(cur)) {
            const double nd = d + e.weight;
            if (nd < dist[e.to]) {
                dist[e.to] = nd;
                prev[e.to] = cur;
                prevEdge.insert_or_assign(e.to, e.data);
                pq.push({nd, e.to});
            }
        }
    }
    if (dist[to] == inf) return {};
    return detail::restore(g, from, to, prev, prevEdge, dist[to]);
}

// Достижимость: можно ли добраться из from в to
template <typename V, typename E>
bool reachable(const Graph<V, E>& g, int from, int to) {
    return bfsPath(g, from, to).found;
}

// Применить функцию ко всем вершинам, достижимым из from (обход в ширину)
template <typename V, typename E, typename Fn>
void forEachReachable(const Graph<V, E>& g, int from, Fn fn) {
    std::unordered_map<int, bool> seen{{from, true}};
    std::queue<int> q;
    q.push(from);
    while (!q.empty()) {
        int cur = q.front();
        q.pop();
        fn(cur, g.vertex(cur));
        for (const auto& e : g.edgesFrom(cur)) {
            if (!seen[e.to]) { seen[e.to] = true; q.push(e.to); }
        }
    }
}

} // namespace containers