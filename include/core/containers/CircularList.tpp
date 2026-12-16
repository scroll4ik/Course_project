#pragma once

namespace core {

// ---- CircularNode ----

template <typename T>
template <typename... Args>
detail::CircularNode<T>::CircularNode(Args&&... args)
    : data(std::forward<Args>(args)...), next(nullptr), prev(nullptr) {}

// ---- CircularListIterator ----

template <typename T, bool C>
CircularListIterator<T, C>::CircularListIterator(NodePtr node, difference_type visited) noexcept
    : node(node), visited(visited) {}

template <typename T, bool C>
template <bool Other, std::enable_if_t<C && !Other, int>>
CircularListIterator<T, C>::CircularListIterator(const CircularListIterator<T, Other>& other) noexcept
    : node(other.node), visited(other.visited) {}

template <typename T, bool C>
typename CircularListIterator<T, C>::reference CircularListIterator<T, C>::operator*() const noexcept {
    return node->data;
}

template <typename T, bool C>
typename CircularListIterator<T, C>::pointer CircularListIterator<T, C>::operator->() const noexcept {
    return &(node->data);
}

template <typename T, bool C>
CircularListIterator<T, C>& CircularListIterator<T, C>::operator++() noexcept {
    node = node->next;
    ++visited;
    return *this;
}

template <typename T, bool C>
CircularListIterator<T, C> CircularListIterator<T, C>::operator++(int) noexcept {
    CircularListIterator tmp = *this;
    ++(*this);
    return tmp;
}

template <typename T, bool C>
CircularListIterator<T, C>& CircularListIterator<T, C>::operator--() noexcept {
    node = node->prev;
    --visited;
    return *this;
}

template <typename T, bool C>
CircularListIterator<T, C> CircularListIterator<T, C>::operator--(int) noexcept {
    CircularListIterator tmp = *this;
    --(*this);
    return tmp;
}

// ---- CircularList ----

template <typename T>
CircularList<T>::~CircularList() { clear(); }

template <typename T>
CircularList<T>::CircularList(const CircularList& other) { cloneFrom(other); }

template <typename T>
CircularList<T>& CircularList<T>::operator=(const CircularList& other) {
    if (this != &other) {
        CircularList tmp(other);
        swap(tmp);
    }
    return *this;
}

template <typename T>
CircularList<T>::CircularList(CircularList&& other) noexcept
    : current(other.current), count(other.count) {
    other.current = nullptr;
    other.count = 0;
}

template <typename T>
CircularList<T>& CircularList<T>::operator=(CircularList&& other) noexcept {
    if (this != &other) {
        clear();
        current = other.current;
        count = other.count;
        other.current = nullptr;
        other.count = 0;
    }
    return *this;
}

template <typename T>
void CircularList<T>::swap(CircularList& other) noexcept {
    using std::swap;
    swap(current, other.current);
    swap(count, other.count);
}

template <typename T>
std::size_t CircularList<T>::size() const noexcept { return count; }

template <typename T>
bool CircularList<T>::empty() const noexcept { return count == 0; }

template <typename T>
T& CircularList<T>::peek() {
    checkNotEmpty();
    return current->data;
}

template <typename T>
const T& CircularList<T>::peek() const {
    checkNotEmpty();
    return current->data;
}

template <typename T>
void CircularList<T>::insert(const T& value) { insertImpl(value); }

template <typename T>
void CircularList<T>::insert(T&& value) { insertImpl(std::move(value)); }

template <typename T>
template <typename... Args>
void CircularList<T>::emplace(Args&&... args) { insertImpl(T(std::forward<Args>(args)...)); }

template <typename T>
T CircularList<T>::removeCurrent() {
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

template <typename T>
void CircularList<T>::clear() noexcept {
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

template <typename T>
void CircularList<T>::rotateNext(std::size_t n) noexcept {
    if (current == nullptr || n == 0) return;
    n %= count;
    for (std::size_t i = 0; i < n; ++i) current = current->next;
}

template <typename T>
void CircularList<T>::rotatePrev(std::size_t n) noexcept {
    if (current == nullptr || n == 0) return;
    n %= count;
    for (std::size_t i = 0; i < n; ++i) current = current->prev;
}

template <typename T>
typename CircularList<T>::iterator CircularList<T>::begin() noexcept { return iterator(current, 0); }

template <typename T>
typename CircularList<T>::iterator CircularList<T>::end() noexcept {
    return iterator(current, static_cast<std::ptrdiff_t>(count));
}

template <typename T>
typename CircularList<T>::const_iterator CircularList<T>::begin() const noexcept {
    return const_iterator(current, 0);
}

template <typename T>
typename CircularList<T>::const_iterator CircularList<T>::end() const noexcept {
    return const_iterator(current, static_cast<std::ptrdiff_t>(count));
}

template <typename T>
typename CircularList<T>::const_iterator CircularList<T>::cbegin() const noexcept { return begin(); }

template <typename T>
typename CircularList<T>::const_iterator CircularList<T>::cend() const noexcept { return end(); }

template <typename T>
void CircularList<T>::checkNotEmpty() const {
    if (empty()) {
        throw StorageException("Кольцевой список пуст",
                               ErrorCode::ContainerEmpty,
                               "CircularList");
    }
}

template <typename T>
template <typename U>
void CircularList<T>::insertImpl(U&& value) {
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

// Копия строится во временном кольце: если копирование элемента бросит исключение,
// временное кольцо освободит уже созданные узлы, а *this останется пустым
template <typename T>
void CircularList<T>::cloneFrom(const CircularList& other) {
    CircularList tmp;
    for (const T& value : other) tmp.insert(value);  // порядок обхода от курсора other
    tmp.rotateNext();                                // вернуть курсор на первый
    swap(tmp);
}

// ---- CircularListAlgorithms ----

template <typename Iter, typename Predicate>
std::size_t CircularListAlgorithms::countIf(Iter first, Iter last, Predicate pred) {
    std::size_t result = 0;
    for (; first != last; ++first) {
        if (pred(*first)) ++result;
    }
    return result;
}

template <typename T, typename Predicate>
CircularList<T> CircularListAlgorithms::filter(const CircularList<T>& list, Predicate pred) {
    CircularList<T> result;
    for (auto it = list.cbegin(); it != list.cend(); ++it) {
        if (pred(*it)) result.insert(*it);
    }
    return result;
}

template <typename T, typename Compare>
void CircularListAlgorithms::sort(CircularList<T>& list, Compare comp) {
    const std::size_t n = list.size();
    if (n < 2) return;

    for (std::size_t pass = 0; pass + 1 < n; ++pass) {
        bool swapped = false;
        auto it = list.begin();
        auto next = it;
        ++next;
        for (std::size_t i = 0; i + 1 < n - pass; ++i, ++it, ++next) {
            if (comp(*next, *it)) {
                using std::swap;
                swap(*it, *next);
                swapped = true;
            }
        }
        if (!swapped) break;
    }
}

template <typename T, typename Predicate>
std::size_t CircularListAlgorithms::countIf(const CircularList<T>& list, Predicate pred) {
    return countIf(list.cbegin(), list.cend(), pred);
}

} // namespace core
