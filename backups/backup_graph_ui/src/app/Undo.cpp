// src/app/Undo.cpp
#include "app/Undo.hpp"

#include <iostream>
#include <utility>

#include "core/io/Format.hpp"
#include "domain/Factories.hpp"

namespace app {

namespace {

template <typename List, typename Factory>
void revert(List& list, const LogRecord& record, Factory make) {
    auto it = findIterator(list, record.id);
    switch (record.operation) {
        case Operation::Add:
            if (it != list.end()) list.erase(it);
            break;
        case Operation::Remove: {
            auto item = make(record.tag);
            restoreFrom(*item, record.snapshot);
            list.push_back(std::move(item));
            break;
        }
        case Operation::Edit:
            if (it != list.end()) restoreFrom(**it, record.snapshot);
            break;
    }
}

} // namespace

void undoLast(Data& d) {
    if (d.journal.empty()) {
        std::cout << "Нет действий для отмены.\n";
        return;
    }
    const LogRecord record = d.journal.pop();
    switch (record.entity) {
        case Entity::Station: revert(d.stations, record, domain::makeStation); break;
        case Entity::Route:   revert(d.routes, record, domain::makeRoute); break;
    }
    rebindRoutes(d);
    std::cout << "Последнее действие отменено.\n";
}

void printJournal(Data& d) {
    if (d.journal.empty()) {
        std::cout << "Журнал пуст.\n";
        return;
    }
    static const char* operations[] = {"", "Добавление", "Удаление", "Изменение"};
    static const char* entities[] = {"", "Станция", "Рейс"};
    std::cout << "Записей: " << d.journal.size() << " из " << d.journal.capacity() << '\n' << '|';
    core::io::printCell(std::cout, "№", 4);
    core::io::printCell(std::cout, "Действие", 12);
    core::io::printCell(std::cout, "Объект", 10);
    core::io::printCell(std::cout, "ID", 6);
    std::cout << '\n';
    int number = 0;
    d.journal.forEach([&number](const LogRecord& r) {
        std::cout << '|';
        core::io::printCell(std::cout, std::to_string(++number), 4);
        core::io::printCell(std::cout, operations[static_cast<int>(r.operation)], 12);
        core::io::printCell(std::cout, entities[static_cast<int>(r.entity)], 10);
        core::io::printCell(std::cout, std::to_string(r.id), 6);
        std::cout << '\n';
    });
}

} // namespace app
