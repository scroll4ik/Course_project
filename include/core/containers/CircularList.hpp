#pragma once

#include <cstddef>
#include <iterator>
#include <type_traits>
#include <utility>

#include "core/exceptions/Exceptions.hpp"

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
    explicit CircularNode(Args&&... args);
};

} // namespace detail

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

    CircularListIterator(NodePtr node, difference_type visited) noexcept;

    template <typename, bool> friend class CircularListIterator;
    friend class CircularList<T>;

public:
    CircularListIterator() = default;

    // Неявное приведение iterator -> const_iterator
    template <bool Other, std::enable_if_t<IsConst && !Other, int> = 0>
    CircularListIterator(const CircularListIterator<T, Other>& other) noexcept;

    reference operator*() const noexcept;
    pointer operator->() const noexcept;

    CircularListIterator& operator++() noexcept;
    CircularListIterator operator++(int) noexcept;
    CircularListIterator& operator--() noexcept;
    CircularListIterator operator--(int) noexcept;

    friend bool operator==(const CircularListIterator& a,
                           const CircularListIterator& b) noexcept {
        return a.node == b.node && a.visited == b.visited;
    }
    friend bool operator!=(const CircularListIterator& a,
                           const CircularListIterator& b) noexcept {
        return !(a == b);
    }
};

template <typename T>
class CircularList {
private:
    using Node = detail::CircularNode<T>;

    Node* current = nullptr;
    std::size_t count = 0;

public:
    using value_type     = T;
    using iterator       = CircularListIterator<T, false>;
    using const_iterator = CircularListIterator<T, true>;

    CircularList() = default;
    ~CircularList();

    CircularList(const CircularList& other);
    CircularList& operator=(const CircularList& other);
    CircularList(CircularList&& other) noexcept;
    CircularList& operator=(CircularList&& other) noexcept;

    void swap(CircularList& other) noexcept;

    std::size_t size() const noexcept;
    bool empty() const noexcept;

    T& peek();
    const T& peek() const;

    // Вставляет ПОСЛЕ курсора и делает новый элемент курсором
    void insert(const T& value);
    void insert(T&& value);

    template <typename... Args>
    void emplace(Args&&... args);

    // Удаляет текущий; курсором становится следующий
    T removeCurrent();

    void clear() noexcept;

    void rotateNext(std::size_t n = 1) noexcept;
    void rotatePrev(std::size_t n = 1) noexcept;

    iterator begin() noexcept;
    iterator end() noexcept;
    const_iterator begin() const noexcept;
    const_iterator end() const noexcept;
    const_iterator cbegin() const noexcept;
    const_iterator cend() const noexcept;

private:
    void checkNotEmpty() const;

    template <typename U>
    void insertImpl(U&& value);

    void cloneFrom(const CircularList& other);
};

class CircularListAlgorithms {
public:
    template <typename Iter, typename Predicate>
    static std::size_t countIf(Iter first, Iter last, Predicate pred);

    template <typename T, typename Predicate>
    static CircularList<T> filter(const CircularList<T>& list, Predicate pred);

    // Сортировка пузырьком по значению; позиции узлов не меняются
    template <typename T, typename Compare>
    static void sort(CircularList<T>& list, Compare comp);

    template <typename T, typename Predicate>
    static std::size_t countIf(const CircularList<T>& list, Predicate pred);
};

} // namespace core

#include "core/containers/CircularList.tpp"
