// include/app/Undo.hpp
#pragma once

#include <sstream>
#include <string>

#include "app/Data.hpp"

namespace app {

// Текст объекта в том же формате, что и в файлах данных
template <typename T>
std::string dump(const T& item) {
    std::ostringstream out;
    item.writeText(out);
    out << '\n';
    return out.str();
}

template <typename T>
void restoreFrom(T& item, const std::string& snapshot) {
    std::istringstream in(snapshot);
    item.readText(in);
}

void undoLast(Data& d);
void printJournal(Data& d);

} // namespace app
