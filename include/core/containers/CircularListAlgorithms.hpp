#pragma once

#include <cstddef>
#include <utility>

#include "core/containers/CircularList.hpp"

namespace core {

class CircularListAlgorithms {
public:
    template <typename Iter, typename Predicate>
    static Iter findIf(Iter first, Iter last, Predicate pred) {
        for (; first != last; ++first) {
            if (pred(*first)) return first;
        }
        return last;
    }

    template <typename Iter, typename Predicate>
    static std::size_t countIf(Iter first, Iter last, Predicate pred) {
        std::size_t result = 0;
        for (; first != last; ++first) {
            if (pred(*first)) ++result;
        }
        return result;
    }

    template <typename Iter, typename Func>
    static Func forEach(Iter first, Iter last, Func func) {
        for (; first != last; ++first) func(*first);
        return func;
    }

    template <typename T, typename Predicate>
    static CircularList<T> filter(const CircularList<T>& list, Predicate pred) {
        CircularList<T> result;
        for (auto it = list.cbegin(); it != list.cend(); ++it) {
            if (pred(*it)) result.insert(*it);
        }
        return result;
    }

    // Сортировка пузырьком по значению; позиции узлов не меняются
    template <typename T, typename Compare>
    static void sort(CircularList<T>& list, Compare comp) {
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

    // Перегрузки под контейнер
    template <typename T, typename Predicate>
    static auto findIf(CircularList<T>& list, Predicate pred) {
        return findIf(list.begin(), list.end(), pred);
    }

    template <typename T, typename Predicate>
    static std::size_t countIf(const CircularList<T>& list, Predicate pred) {
        return countIf(list.cbegin(), list.cend(), pred);
    }

    template <typename T, typename Func>
    static void forEach(CircularList<T>& list, Func func) {
        forEach(list.begin(), list.end(), func);
    }
};

} // namespace core