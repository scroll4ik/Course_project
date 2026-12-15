// src/ui/Browse.cpp
#include "ui/Browse.hpp"

#include <algorithm>
#include <iostream>
#include <vector>

#include "core/io/SafeInput.hpp"
#include "ui/Helpers.hpp"
#include "ui/MenuItem.hpp"
#include "ui/Routing.hpp"

namespace ui {

using namespace domain;
using app::Data;

namespace {

std::vector<RouteRow> allRows(const Data& d) {
    std::vector<RouteRow> rows;
    for (const auto& r : d.routes) rows.push_back({r.get(), r->getTicketPrice()});
    return rows;
}

void printSorted(const Data& d, int mode) {
    auto rows = allRows(d);
    std::stable_sort(rows.begin(), rows.end(), [mode](const RouteRow& a, const RouteRow& b) {
        switch (mode) {
            case 1: return a.route->getDepartureDate() + a.route->getDepartureTime() <
                           b.route->getDepartureDate() + b.route->getDepartureTime();
            case 2: return a.price < b.price;
            default: return a.route->getFreeSeats() > b.route->getFreeSeats();
        }
    });
    printRows(rows);
}

void showRouteDetails(const Data& d) {
    const Route* r = askRoute(d);
    if (!r) return;
    r->printTableHeader(std::cout);
    std::cout << '\n';
    printRoute(std::cout, *r);
    std::cout << '\n';
    printRouteStations(*r);
}

void findDirectRoutes(const Data& d) {
    const Station* from = askStation(d, "Откуда: ");
    if (!from) return;
    const Station* to = askStation(d, "Куда: ");
    if (!to) return;

    std::vector<RouteRow> rows;
    for (const auto& r : d.routes) {
        const std::size_t a = r->indexOf(from->getId());
        const std::size_t b = r->indexOf(to->getId());
        if (a == Route::npos || b == Route::npos || a >= b) continue;
        if (!r->stopsAt(a) || !r->stopsAt(b)) continue;
        rows.push_back({r.get(), segmentPrice(*r, a, b)});
    }
    std::cout << "Прямые рейсы (цена за участок):\n";
    printRows(rows);
}

void findRoutesThroughStation(const Data& d) {
    const Station* s = askStation(d, "Станция: ");
    if (!s) return;
    std::vector<RouteRow> rows;
    for (const auto& r : d.routes) {
        if (r->indexOf(s->getId()) != Route::npos) rows.push_back({r.get(), r->getTicketPrice()});
    }
    printRows(rows);
}

void findRoutesByDate(const Data& d) {
    const std::string date = core::io::inputLine(std::cin, "Дата (ГГГГ-ММ-ДД): ", "Route::departureDate");
    std::vector<RouteRow> rows;
    for (const auto& r : d.routes) {
        if (r->getDepartureDate() == date) rows.push_back({r.get(), r->getTicketPrice()});
    }
    std::stable_sort(rows.begin(), rows.end(), [](const RouteRow& a, const RouteRow& b) {
        return a.route->getDepartureTime() < b.route->getDepartureTime();
    });
    printRows(rows);
}

} // namespace

void browseMenu(const Data& d) {
    runMenu("Просмотр и поиск", {
        {"Все рейсы (по видам)",            [&d] { printRoutes(d.routes); }},
        {"Расписание по дате и времени",    [&d] { printSorted(d, 1); }},
        {"Рейсы по возрастанию цены",       [&d] { printSorted(d, 2); }},
        {"Рейсы по числу свободных мест",   [&d] { printSorted(d, 3); }},
        {"Подробно о рейсе",                [&d] { showRouteDetails(d); }},
        {"Прямые рейсы между станциями",    [&d] { findDirectRoutes(d); }},
        {"Рейсы через станцию",             [&d] { findRoutesThroughStation(d); }},
        {"Рейсы на дату",                   [&d] { findRoutesByDate(d); }},
        {"Станции",                         [&d] { printStations(d.stations); }},
    });
}

} // namespace ui
