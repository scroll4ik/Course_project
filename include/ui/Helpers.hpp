// include/ui/Helpers.hpp
#pragma once

#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "app/Data.hpp"
#include "domain/routes/Route.hpp"
#include "domain/stations/Station.hpp"
#include "domain/users/Person.hpp"

namespace ui {

using app::PersonList;
using app::RouteList;
using app::StationList;

// Строка краткой таблицы рейсов: рейс и цена (всего рейса или участка)
struct RouteRow {
    const domain::Route* route;
    double price;
};

// ---------- Ввод ----------
int askId(const char* prompt, const char* context);
domain::Route* askRoute(const app::Data& d);
domain::Station* askStation(const app::Data& d, const char* prompt);

// Ввод по конкретному типу: оператор >> выбирается по статическому типу
template <typename Base, typename T>
std::unique_ptr<Base> readAs() {
    auto item = std::make_unique<T>();
    std::cin >> *item;
    return item;
}

std::unique_ptr<domain::Route> readRoute(domain::RouteKind kind);
std::unique_ptr<domain::Station> readStation(int type);
std::unique_ptr<domain::Person> readUser(const app::Data& d, domain::PersonRole role);
void registerClient(app::Data& d);

// ---------- Поиск ----------
domain::Station* findStationByName(const StationList& stations, const std::string& name);
domain::Person* findUserByLogin(const PersonList& users, const std::string& login);
bool routeUsesStation(const RouteList& routes, int stationId);

// ---------- Вывод ----------
const char* routeKindName(domain::RouteKind kind);
void printRoute(std::ostream& os, const domain::Route& r);
void printUser(std::ostream& os, const domain::Person& p);
void printStations(const StationList& stations);
void printUsers(const PersonList& users);
void printRoutes(const RouteList& routes);
void printRows(const std::vector<RouteRow>& rows);
void printRouteStations(const domain::Route& r);

// Шапка печатается один раз для каждого вида: у видов разные столбцы
template <typename List, typename Printer>
void printByKind(const List& items, const char* emptyText, Printer printer) {
    if (items.empty()) {
        std::cout << emptyText << '\n';
        return;
    }
    std::vector<int> printed;
    for (const auto& item : items) {
        const int kind = static_cast<int>(item->kind());
        if (std::find(printed.begin(), printed.end(), kind) != printed.end()) continue;
        printed.push_back(kind);

        item->printTableHeader(std::cout);
        std::cout << '\n';
        for (const auto& other : items) {
            if (static_cast<int>(other->kind()) != kind) continue;
            printer(std::cout, *other);
            std::cout << '\n';
        }
    }
}

} // namespace ui
