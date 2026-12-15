// include/ui/Console.hpp
#pragma once

#include <algorithm>
#include <functional>
#include <iostream>
#include <memory>
#include <vector>

#include "app/ScheduleManager.hpp"

namespace ui {

// ---------- Ввод ----------
int askId(const char* prompt, const char* context);
std::unique_ptr<domain::Route> readRoute(domain::RouteKind kind);
std::unique_ptr<domain::Person> readPerson(const app::ScheduleManager& manager, domain::PersonRole role);

// ---------- Вывод ----------
const char* routeKindName(domain::RouteKind kind);
void printRoute(std::ostream& os, const domain::Route& r);
void printUsers(const domain::PersonRing& users);
void printRoutes(const domain::RouteRing& routes);
// Краткая таблица найденных рейсов; price задаёт цену в строке (участка или всего рейса)
void printRouteTable(const app::RouteView& view, const std::function<double(const domain::Route&)>& price);
void printRoutePath(const domain::Route& r);
void printJournal(app::ActionLog& journal);
void printStatistics(const app::ScheduleManager& manager);

// Таблицы печатаются по видам (у видов разные столбцы), внутри вида - по возрастанию ID
template <typename Ring, typename Printer>
void printByKind(const Ring& items, const char* emptyText, Printer printer) {
    if (items.empty()) {
        std::cout << emptyText << '\n';
        return;
    }
    std::vector<const typename Ring::value_type::element_type*> sorted;
    for (const auto& item : items) sorted.push_back(item.get());
    std::sort(sorted.begin(), sorted.end(),
              [](const auto* a, const auto* b) { return a->getId() < b->getId(); });

    std::vector<int> printed;
    for (const auto* item : sorted) {
        const int kind = static_cast<int>(item->kind());
        if (std::find(printed.begin(), printed.end(), kind) != printed.end()) continue;
        printed.push_back(kind);

        item->printTableHeader(std::cout);
        std::cout << '\n';
        for (const auto* other : sorted) {
            if (static_cast<int>(other->kind()) != kind) continue;
            printer(std::cout, *other);
            std::cout << '\n';
        }
    }
}

} // namespace ui
