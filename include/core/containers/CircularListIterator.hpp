#pragma once

#include <cstddef>
#include <iterator>
#include <type_traits>

namespace core {

template <typename T>
class CircularList;

namespace detail {

// Узел кольца: данные + два указателя
template <typename T>
struct CircularNode {
    T data;
    CircularNode* next;
    CircularNode* prev;

    template <typename... Args>
    explicit CircularNode(Args&&... args)
        : data(std::forward<Args>(args)...), next(nullptr), prev(nullptr) {}
};

} // namespace detail

/**
 * @brief Двунаправленный итератор кольца (один шаблон для iterator / const_iterator).
 *
 * Сравнивается по паре (узел, счётчик шагов), поэтому диапазон [begin, end)
 * обходит кольцо ровно один раз, хотя после последнего узла идёт снова первый.
 */
template <typename T, bool IsConst>
class CircularListIterator {
public:
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type        = T;
    using difference_type   = std::ptrdiff_t;
    using pointer           = std::conditional_t<IsConst, const T*, T*>;
    using reference         = std::conditional_t<IsConst, const T&, T&>;

private:
    using Node    = detail::CircularNode<T>;
    using NodePtr = std::conditional_t<IsConst, const Node*, Node*>;

    NodePtr node = nullptr;
    difference_type visited = 0;

    CircularListIterator(NodePtr node, difference_type visited) noexcept
        : node(node), visited(visited) {}

    template <typename, bool> friend class CircularListIterator;
    friend class CircularList<T>;

public:
    CircularListIterator() = default;

    // Неявное приведение iterator -> const_iterator
    template <bool Other, std::enable_if_t<IsConst && !Other, int> = 0>
    CircularListIterator(const CircularListIterator<T, Other>& other) noexcept
        : node(other.node), visited(other.visited) {}

    reference operator*() const noexcept { return node->data; }
    pointer operator->() const noexcept { return &(node->data); }

    CircularListIterator& operator++() noexcept {
        node = node->next;
        ++visited;
        return *this;
    }
    CircularListIterator operator++(int) noexcept {
        CircularListIterator tmp = *this;
        ++(*this);
        return tmp;
    }
    CircularListIterator& operator--() noexcept {
        node = node->prev;
        --visited;
        return *this;
    }
    CircularListIterator operator--(int) noexcept {
        CircularListIterator tmp = *this;
        --(*this);
        return tmp;
    }

    friend bool operator==(const CircularListIterator& a,
                           const CircularListIterator& b) noexcept {
        return a.node == b.node && a.visited == b.visited;
    }
    friend bool operator!=(const CircularListIterator& a,
                           const CircularListIterator& b) noexcept {
        return !(a == b);
    }
};

} // namespace core