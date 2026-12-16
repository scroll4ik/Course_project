// include/ui/Console.hpp
#pragma once

#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "app/ScheduleManager.hpp"
#include "core/io/Format.hpp"

namespace ui {

// ---------- Единые подписи ----------
inline void printError(const std::string& text) {
    std::cout << core::io::paint("Ошибка:", core::io::Style::Error) << ' ' << text << '\n';
}
inline void printWarning(const std::string& text) {
    std::cout << core::io::paint("Предупреждение:", core::io::Style::Warning) << ' ' << text << '\n';
}
inline void printDone(const std::string& text) {
    std::cout << core::io::paint("Готово:", core::io::Style::Success) << ' ' << text << '\n';
}
inline void printEmpty(const std::string& text) {
    std::cout << core::io::paint(text, core::io::Style::Muted) << '\n';
}
// Пауза перед очисткой экрана, чтобы пользователь успел прочитать вывод (только в терминале)
inline void waitEnter() {
    if (!core::io::clearEnabled()) return;
    std::cout << core::io::paint("Нажмите Enter, чтобы продолжить...", core::io::Style::Muted);
    std::string line;
    std::getline(std::cin, line);
}
inline void printHeading(const std::string& text) {
    std::cout << '\n' << core::io::paint("--- " + text + " ---", core::io::Style::Heading) << '\n';
}

// ---------- Ввод ----------
int askId(const char* prompt, const char* context);
std::unique_ptr<domain::Route> readRoute(domain::RouteKind kind);
std::unique_ptr<domain::Person> readPerson(const app::ScheduleManager& manager, domain::PersonRole role);

// ---------- Вывод ----------
const char* routeKindName(domain::RouteKind kind);
void printUsers(const domain::PersonRing& users);
// Рейсы и билеты печатаются двумя блоками: актуальные и ушедшие (по модельному времени менеджера)
void printRoutes(const app::ScheduleManager& manager);
void printRouteTable(const app::ScheduleManager& manager, const app::RouteView& view,
                     const std::string& from, const std::string& to);
void printRoutePath(const domain::Route& r);
void printTickets(const app::ScheduleManager& manager, const domain::Client& client);
void printJournal(const app::ActionLog& journal);
void printStatistics(const app::ScheduleManager& manager);

// Таблицы печатаются по видам (у видов разные столбцы), внутри вида - по возрастанию ID
template <typename Ring>
void printByKind(const Ring& items, const char* emptyText) {
    if (items.empty()) {
        printEmpty(emptyText);
        return;
    }
    std::vector<const typename Ring::value_type::element_type*> sorted;
    for (const auto& item : items) sorted.push_back(item.get());
    std::sort(sorted.begin(), sorted.end(), [](const auto* a, const auto* b) { return a->getId() < b->getId(); });

    std::vector<int> printed;
    for (const auto* item : sorted) {
        const int kind = static_cast<int>(item->kind());
        if (std::find(printed.begin(), printed.end(), kind) != printed.end()) continue;
        printed.push_back(kind);
        item->printTableHeader(std::cout);
        std::cout << '\n';
        for (const auto* other : sorted) {
            if (static_cast<int>(other->kind()) == kind) std::cout << *other << '\n';  // виртуальный вывод
        }
    }
}

} // namespace ui
