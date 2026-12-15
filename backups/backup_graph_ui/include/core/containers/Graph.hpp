// include/containers/Graph.hpp
#pragma once

#include <cstddef>
#include <iterator>
#include <map>
#include <utility>
#include <vector>

#include "core/exceptions/Exceptions.hpp"

namespace containers {

template <typename V, typename E>
class Graph {
public:
    struct Edge {
        int to;
        double weight;
        E data;
    };

private:
    struct Node {
        V value;
        std::vector<Edge> out;
    };
    using Storage = std::map<int, Node>;

public:
    // Итератор по вершинам: *it возвращает V&, it.id() - идентификатор вершины
    template <bool Const>
    class BasicIterator {
        using Inner = std::conditional_t<Const, typename Storage::const_iterator,
                                         typename Storage::iterator>;
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = V;
        using difference_type = std::ptrdiff_t;
        using pointer = std::conditional_t<Const, const V*, V*>;
        using reference = std::conditional_t<Const, const V&, V&>;

        BasicIterator() = default;
        explicit BasicIterator(Inner it) : it(it) {}

        reference operator*() const { return it->second.value; }
        pointer operator->() const { return &it->second.value; }
        int id() const { return it->first; }

        BasicIterator& operator++() { ++it; return *this; }
        BasicIterator operator++(int) { auto tmp = *this; ++it; return tmp; }
        bool operator==(const BasicIterator& o) const { return it == o.it; }
        bool operator!=(const BasicIterator& o) const { return it != o.it; }

    private:
        Inner it{};
    };

    using iterator = BasicIterator<false>;
    using const_iterator = BasicIterator<true>;

    iterator begin() { return iterator(nodes.begin()); }
    iterator end() { return iterator(nodes.end()); }
    const_iterator begin() const { return const_iterator(nodes.begin()); }
    const_iterator end() const { return const_iterator(nodes.end()); }

    std::size_t size() const noexcept { return nodes.size(); }
    bool empty() const noexcept { return nodes.empty(); }
    bool hasVertex(int id) const { return nodes.count(id) > 0; }

    void addVertex(int id, V value) {
        if (!nodes.emplace(id, Node{std::move(value), {}}).second) {
            throw core::StorageException("Вершина уже существует",
                                         core::ErrorCode::DuplicateVertex, "Graph::addVertex");
        }
    }

    void removeVertex(int id) {
        node(id);
        nodes.erase(id);
        for (auto& [key, n] : nodes) {
            auto& out = n.out;
            for (std::size_t i = 0; i < out.size();) {
                if (out[i].to == id) out.erase(out.begin() + static_cast<std::ptrdiff_t>(i));
                else ++i;
            }
        }
    }

    V& vertex(int id) { return node(id).value; }
    const V& vertex(int id) const { return node(id).value; }

    void addEdge(int from, int to, double weight, E data) {
        if (weight < 0.0) {
            throw core::ValidationException("Вес ребра не может быть отрицательным",
                                            core::ErrorCode::ValueOutOfRange, "Graph::addEdge");
        }
        node(to);
        node(from).out.push_back(Edge{to, weight, std::move(data)});
    }

    // Удаляет все рёбра from -> to; возвращает число удалённых
    std::size_t removeEdges(int from, int to) {
        auto& out = node(from).out;
        std::size_t before = out.size();
        for (std::size_t i = 0; i < out.size();) {
            if (out[i].to == to) out.erase(out.begin() + static_cast<std::ptrdiff_t>(i));
            else ++i;
        }
        return before - out.size();
    }

    bool hasEdge(int from, int to) const {
        for (const auto& e : node(from).out) {
            if (e.to == to) return true;
        }
        return false;
    }

    const std::vector<Edge>& edgesFrom(int id) const { return node(id).out; }

private:
    Node& node(int id) {
        auto it = nodes.find(id);
        if (it == nodes.end()) {
            throw core::StorageException("Вершина не найдена",
                                         core::ErrorCode::VertexNotFound, "Graph::node");
        }
        return it->second;
    }
    const Node& node(int id) const {
        auto it = nodes.find(id);
        if (it == nodes.end()) {
            throw core::StorageException("Вершина не найдена",
                                         core::ErrorCode::VertexNotFound, "Graph::node");
        }
        return it->second;
    }

    Storage nodes;
};

} // namespace containers