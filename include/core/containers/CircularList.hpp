#pragma once

#include <cstddef>
#include <utility>

#include "core/containers/CircularListIterator.hpp"
#include "core/exceptions/Exceptions.hpp"

namespace core {

/**
 * @brief Кольцевой двусвязный список без головы и хвоста.
 *
 * Позиция задаётся курсором current и счётчиком count.
 * Диапазон [begin(), end()) — линейный обход кольца ровно count шагов от курсора.
 */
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
    ~CircularList() { clear(); }

    CircularList(const CircularList& other) { cloneFrom(other); }

    CircularList& operator=(const CircularList& other) {
        if (this != &other) {
            CircularList tmp(other);
            swap(tmp);
        }
        return *this;
    }

    CircularList(CircularList&& other) noexcept
        : current(other.current), count(other.count) {
        other.current = nullptr;
        other.count = 0;
    }

    CircularList& operator=(CircularList&& other) noexcept {
        if (this != &other) {
            clear();
            current = other.current;
            count = other.count;
            other.current = nullptr;
            other.count = 0;
        }
        return *this;
    }

    void swap(CircularList& other) noexcept {
        using std::swap;
        swap(current, other.current);
        swap(count, other.count);
    }

    std::size_t size() const noexcept { return count; }
    bool empty() const noexcept { return count == 0; }

    T& peek() {
        checkNotEmpty();
        return current->data;
    }
    const T& peek() const {
        checkNotEmpty();
        return current->data;
    }

    // Вставляет ПОСЛЕ курсора и делает новый элемент курсором
    void insert(const T& value) { insertImpl(value); }
    void insert(T&& value) { insertImpl(std::move(value)); }

    template <typename... Args>
    void emplace(Args&&... args) { insertImpl(T(std::forward<Args>(args)...)); }

    // Удаляет текущий; курсором становится следующий
    T removeCurrent() {
        checkNotEmpty();
        Node* victim = current;
        Node* next = victim->next;
        T result = std::move(victim->data);

        if (count == 1) {
            current = nullptr;
        } else {
            victim->prev->next = next;
            next->prev = victim->prev;
            current = next;
        }
        delete victim;
        --count;
        return result;
    }

    void clear() noexcept {
        if (current == nullptr) {
            count = 0;
            return;
        }
        Node* node = current;
        for (std::size_t i = 0; i < count; ++i) {
            Node* next = node->next;
            delete node;
            node = next;
        }
        current = nullptr;
        count = 0;
    }

    void rotateNext(std::size_t n = 1) noexcept {
        if (current == nullptr || n == 0) return;
        n %= count;
        for (std::size_t i = 0; i < n; ++i) current = current->next;
    }

    void rotatePrev(std::size_t n = 1) noexcept {
        if (current == nullptr || n == 0) return;
        n %= count;
        for (std::size_t i = 0; i < n; ++i) current = current->prev;
    }

    iterator begin() noexcept { return iterator(current, 0); }
    iterator end() noexcept { return iterator(current, static_cast<std::ptrdiff_t>(count)); }

    const_iterator begin() const noexcept { return const_iterator(current, 0); }
    const_iterator end() const noexcept { return const_iterator(current, static_cast<std::ptrdiff_t>(count)); }

    const_iterator cbegin() const noexcept { return begin(); }
    const_iterator cend() const noexcept { return end(); }

private:
    void checkNotEmpty() const {
        if (empty()) {
            throw ContainerException("Кольцевой список пуст",
                                     ErrorCode::ContainerEmpty,
                                     "CircularList");
        }
    }

    template <typename U>
    void insertImpl(U&& value) {
        Node* node = new Node(std::forward<U>(value));
        if (current == nullptr) {
            node->next = node;
            node->prev = node;
        } else {
            Node* after = current->next;
            node->next = after;
            node->prev = current;
            current->next = node;
            after->prev = node;
        }
        current = node;
        ++count;
    }

    void cloneFrom(const CircularList& other) {
        if (other.current == nullptr) return;

        Node* first = new Node(other.current->data);
        Node* prev = first;
        Node* src = other.current->next;
        for (std::size_t i = 1; i < other.count; ++i) {
            Node* node = new Node(src->data);
            node->prev = prev;
            prev->next = node;
            prev = node;
            src = src->next;
        }
        prev->next = first;
        first->prev = prev;

        current = first;
        count = other.count;
    }
};

} // namespace core