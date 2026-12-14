// src/ui/Routing.cpp
#include "ui/Routing.hpp"

#include <iostream>
#include <vector>

#include "core/io/Format.hpp"
#include "ui/Helpers.hpp"
#include "ui/MenuItem.hpp"

namespace ui {

using namespace domain;
using app::Data;

// Ребро графа - участок рейса между двумя станциями, где рейс останавливается.
// Вес ребра - цена участка.
RouteGraph buildGraph(const Data& d) {
    RouteGraph g;
    for (const auto& s : d.stations) g.addVertex(s->getId(), s.get());
    for (const auto& r : d.routes) {
        const auto& st = r->getStations();
        for (std::size_t i = 0; i < st.size(); ++i) {
            if (!r->stopsAt(i)) continue;
            for (std::size_t j = i + 1; j < st.size(); ++j) {
                if (!r->stopsAt(j)) continue;
                g.addEdge(st[i]->getId(), st[j]->getId(), segmentPrice(*r, i, j), r.get());
            }
        }
    }
    return g;
}

RoutePath findPath(const RouteGraph& g, SearchMode mode, int from, int to) {
    return mode == SearchMode::Cheapest ? containers::dijkstra(g, from, to)
                                        : containers::bfsPath(g, from, to);
}

// Печатает участки пути и возвращает цену одного билета по всему пути
double printPath(const RoutePath& path) {
    std::cout << "Участков: " << path.edges.size() << '\n' << '|';
    core::io::printCell(std::cout, "Рейс", 6);
    core::io::printCell(std::cout, "Откуда", 20);
    core::io::printCell(std::cout, "Куда", 20);
    core::io::printCell(std::cout, "Дата", 11);
    core::io::printCell(std::cout, "Время", 6);
    core::io::printCell(std::cout, "Цена", 9);
    std::cout << '\n';

    double total = 0.0;
    for (std::size_t i = 0; i < path.edges.size(); ++i) {
        const Route* r = path.edges[i];
        const std::size_t a = r->indexOf(path.vertices[i]);
        const std::size_t b = r->indexOf(path.vertices[i + 1]);
        const double price = segmentPrice(*r, a, b);
        total += price;

        std::cout << '|';
        core::io::printCell(std::cout, std::to_string(r->getId()), 6);
        core::io::printCell(std::cout, r->getStations()[a]->getName(), 20);
        core::io::printCell(std::cout, r->getStations()[b]->getName(), 20);
        core::io::printCell(std::cout, r->getDepartureDate(), 11);
        core::io::printCell(std::cout, r->getDepartureTime(), 6);
        core::io::printCell(std::cout, core::io::formatDouble(price, 2), 9);
        std::cout << '\n';
    }
    std::cout << "Цена одного билета на весь путь: " << core::io::formatDouble(total, 2) << '\n';
    return total;
}

bool askStationPair(const Data& d, const Station*& from, const Station*& to) {
    from = askStation(d, "Откуда: ");
    if (!from) return false;
    to = askStation(d, "Куда: ");
    if (!to) return false;
    if (from == to) {
        std::cout << "Станции отправления и прибытия совпадают.\n";
        return false;
    }
    return true;
}

namespace {

void compareAlgorithms(const Data& d) {
    const Station *from = nullptr, *to = nullptr;
    if (!askStationPair(d, from, to)) return;
    const RouteGraph g = buildGraph(d);

    const auto cheap = findPath(g, SearchMode::Cheapest, from->getId(), to->getId());
    const auto few = findPath(g, SearchMode::FewestSegments, from->getId(), to->getId());
    if (!cheap.found || !few.found) {
        std::cout << "Путь между станциями не найден.\n";
        return;
    }
    std::cout << "\nДейкстра (дешевле всего): участков " << cheap.edges.size()
              << ", стоимость " << core::io::formatDouble(cheap.cost, 2) << '\n';
    printPath(cheap);
    std::cout << "\nПоиск в ширину (меньше пересадок): участков " << few.edges.size() << '\n';
    printPath(few);
}

void showReachable(const Data& d) {
    const Station* from = askStation(d, "Станция отправления: ");
    if (!from) return;
    const RouteGraph g = buildGraph(d);
    int count = 0;
    std::cout << "Достижимые станции:\n";
    containers::forEachReachable(g, from->getId(), [&](int id, const auto& station) {
        if (id == from->getId()) return;
        std::cout << " - " << station->getName() << " (" << station->getCity() << ")\n";
        ++count;
    });
    if (count == 0) std::cout << "Из этой станции никуда не добраться.\n";
}

void checkReachability(const Data& d) {
    const Station *from = nullptr, *to = nullptr;
    if (!askStationPair(d, from, to)) return;
    const RouteGraph g = buildGraph(d);
    std::cout << (containers::reachable(g, from->getId(), to->getId())
                      ? "Добраться можно.\n" : "Добраться нельзя.\n");
}

void findOptimalPath(const Data& d, SearchMode mode) {
    const Station *from = nullptr, *to = nullptr;
    if (!askStationPair(d, from, to)) return;
    const RouteGraph g = buildGraph(d);
    const auto path = findPath(g, mode, from->getId(), to->getId());
    if (!path.found) {
        std::cout << "Путь между станциями не найден.\n";
        return;
    }
    printPath(path);
}

} // namespace

void graphMenu(const Data& d) {
    runMenu("Поиск пути (алгоритмы графа)", {
        {"Самый дешёвый путь (Дейкстра)",            [&d] { findOptimalPath(d, SearchMode::Cheapest); }},
        {"Путь с минимумом участков (поиск в ширину)", [&d] { findOptimalPath(d, SearchMode::FewestSegments); }},
        {"Сравнить оба алгоритма",                   [&d] { compareAlgorithms(d); }},
        {"Станции, достижимые из выбранной",         [&d] { showReachable(d); }},
        {"Проверить достижимость",                   [&d] { checkReachability(d); }},
    });
}

} // namespace ui
