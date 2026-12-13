// src/main.cpp
#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "core/containers/Graph.hpp"
#include "core/containers/GraphAlgorithms.hpp"
#include "core/exceptions/Exceptions.hpp"
#include "core/io/ConsoleEncoding.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"
#include "domain/routes/PassThroughRoute.hpp"
#include "domain/routes/StoppingRoute.hpp"
#include "domain/stations/FreightStation.hpp"
#include "domain/stations/PassengerStation.hpp"
#include "domain/trains/FreightTrain.hpp"
#include "domain/trains/PassengerTrain.hpp"
#include "storage/ScheduleStorage.hpp"

using namespace domain;
using storage::ScheduleStorage;

namespace {

using TrainList = ScheduleStorage::TrainList;
using StationList = ScheduleStorage::StationList;
using RouteList = ScheduleStorage::RouteList;
using RouteGraph = containers::Graph<Station*, Route*>;

struct Data {
    TrainList trains;
    StationList stations;
    RouteList routes;
};

std::unique_ptr<Train> makeTrain(int tag) {
    switch (static_cast<TrainKind>(tag)) {
        case TrainKind::Passenger: return std::make_unique<PassengerTrain>();
        case TrainKind::Freight:   return std::make_unique<FreightTrain>();
    }
    return nullptr;
}

std::unique_ptr<Station> makeStation(int tag) {
    switch (static_cast<StationKind>(tag)) {
        case StationKind::Passenger: return std::make_unique<PassengerStation>();
        case StationKind::Freight:   return std::make_unique<FreightStation>();
    }
    return nullptr;
}

std::unique_ptr<Route> makeRoute(int tag) {
    switch (static_cast<RouteKind>(tag)) {
        case RouteKind::Stopping:    return std::make_unique<StoppingRoute>();
        case RouteKind::PassThrough: return std::make_unique<PassThroughRoute>();
    }
    return nullptr;
}

template <typename List>
auto* findById(const List& list, int id) {
    for (const auto& item : list) {
        if (item->getId() == id) return item.get();
    }
    return static_cast<decltype(list.front().get())>(nullptr);
}

Station* findStationByName(const StationList& stations, const std::string& name) {
    for (const auto& s : stations) {
        if (s->getName() == name) return s.get();
    }
    return nullptr;
}

// Шапка печатается один раз для каждого вида (у видов разные столбцы)
template <typename List>
void printByKind(const List& items, const char* emptyText) {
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
            if (static_cast<int>(other->kind()) == kind) std::cout << *other << '\n';
        }
    }
}

void printRoutes(const RouteList& routes) {
    if (routes.empty()) {
        std::cout << "Расписание пусто.\n";
        return;
    }
    routes.front()->printTableHeader(std::cout);
    std::cout << '\n';
    for (const auto& r : routes) std::cout << *r << '\n';
}

bool routeUsesTrain(const RouteList& routes, int trainId) {
    return std::any_of(routes.begin(), routes.end(),
                       [trainId](const auto& r) { return r->getTrainId() == trainId; });
}

bool routeUsesStation(const RouteList& routes, const std::string& name) {
    return std::any_of(routes.begin(), routes.end(), [&name](const auto& r) {
        return r->getOrigin() == name || r->getDestination() == name;
    });
}

// ---------- Администратор ----------

void addTrain(Data& d) {
    const int type = core::io::inputInt(std::cin, "Тип поезда (1 - пассажирский, 2 - грузовой): ",
                                        "menu::trainType", 1, 2);
    std::unique_ptr<Train> train = makeTrain(type);

    std::cin >> *train;
    if (findById(d.trains, train->getId())) {
        throw core::ValidationException("Поезд с таким ID уже существует",
                                        core::ErrorCode::ValueOutOfRange, "Train::id");
    }
    d.trains.push_back(std::move(train));
    std::cout << "Поезд добавлен.\n";
}

void removeTrain(Data& d) {
    const int id = core::io::inputInt(std::cin, "ID поезда для удаления: ", "Train::id", 1);
    if (routeUsesTrain(d.routes, id)) {
        std::cout << "Нельзя удалить: поезд используется в расписании.\n";
        return;
    }
    auto it = std::remove_if(d.trains.begin(), d.trains.end(),
                             [id](const auto& t) { return t->getId() == id; });
    if (it == d.trains.end()) {
        std::cout << "Поезд не найден.\n";
        return;
    }
    d.trains.erase(it, d.trains.end());
    std::cout << "Поезд удалён.\n";
}

void addStation(Data& d) {
    const int type = core::io::inputInt(std::cin, "Тип станции (1 - пассажирская, 2 - грузовая): ",
                                        "menu::stationType", 1, 2);
    std::unique_ptr<Station> station = makeStation(type);

    std::cin >> *station;
    if (findById(d.stations, station->getId()) ||
        findStationByName(d.stations, station->getName())) {
        throw core::ValidationException("Станция с таким ID или названием уже существует",
                                        core::ErrorCode::ValueOutOfRange, "Station::id");
    }
    d.stations.push_back(std::move(station));
    std::cout << "Станция добавлена.\n";
}

void removeStation(Data& d) {
    const int id = core::io::inputInt(std::cin, "ID станции для удаления: ", "Station::id", 1);
    Station* st = findById(d.stations, id);
    if (!st) {
        std::cout << "Станция не найдена.\n";
        return;
    }
    if (routeUsesStation(d.routes, st->getName())) {
        std::cout << "Нельзя удалить: станция используется в расписании.\n";
        return;
    }
    d.stations.erase(std::remove_if(d.stations.begin(), d.stations.end(),
                         [id](const auto& s) { return s->getId() == id; }),
                     d.stations.end());
    std::cout << "Станция удалена.\n";
}

void addRoute(Data& d) {
    if (d.trains.empty() || d.stations.size() < 2) {
        std::cout << "Для маршрута нужны хотя бы один поезд и две станции.\n";
        return;
    }
    const int type = core::io::inputInt(std::cin, "Тип маршрута (1 - остановочный, 2 - проходной): ",
                                        "menu::routeType", 1, 2);
    std::unique_ptr<Route> route = makeRoute(type);
    std::cin >> *route;

    if (findById(d.routes, route->getId())) {
        throw core::ValidationException("Маршрут с таким ID уже существует",
                                        core::ErrorCode::ValueOutOfRange, "Route::id");
    }
    if (!findStationByName(d.stations, route->getOrigin()) ||
        !findStationByName(d.stations, route->getDestination())) {
        throw core::ValidationException("Начальная и конечная станции должны существовать",
                                        core::ErrorCode::ValueOutOfRange, "Route::origin");
    }
    Train* train = findById(d.trains, route->getPendingTrainId());
    if (!train) {
        throw core::StorageException("Поезд с указанным ID не найден",
                                     core::ErrorCode::NotFound, "Route::train");
    }
    route->bindTrain(train);
    d.routes.push_back(std::move(route));
    std::cout << "Маршрут добавлен в расписание.\n";
}

void removeRoute(Data& d) {
    const int id = core::io::inputInt(std::cin, "ID маршрута для удаления: ", "Route::id", 1);
    auto it = std::remove_if(d.routes.begin(), d.routes.end(),
                             [id](const auto& r) { return r->getId() == id; });
    if (it == d.routes.end()) {
        std::cout << "Маршрут не найден.\n";
        return;
    }
    d.routes.erase(it, d.routes.end());
    std::cout << "Маршрут удалён.\n";
}

void adminMenu(Data& d) {
    while (true) {
        std::cout << "\n--- Администратор ---\n"
                     "1. Добавить поезд\n2. Удалить поезд\n3. Показать поезда\n"
                     "4. Добавить станцию\n5. Удалить станцию\n6. Показать станции\n"
                     "7. Добавить маршрут\n8. Удалить маршрут\n9. Показать расписание\n"
                     "0. Назад\n";
        try {
            switch (core::io::inputInt(std::cin, "Выбор: ", "menu::admin", 0, 9)) {
                case 1: addTrain(d); break;
                case 2: removeTrain(d); break;
                case 3: printByKind(d.trains, "Список поездов пуст."); break;
                case 4: addStation(d); break;
                case 5: removeStation(d); break;
                case 6: printByKind(d.stations, "Список станций пуст."); break;
                case 7: addRoute(d); break;
                case 8: removeRoute(d); break;
                case 9: printRoutes(d.routes); break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}

// ---------- Покупатель ----------

RouteGraph buildGraph(const Data& d) {
    RouteGraph g;
    for (const auto& s : d.stations) g.addVertex(s->getId(), s.get());
    for (const auto& r : d.routes) {
        Station* from = findStationByName(d.stations, r->getOrigin());
        Station* to = findStationByName(d.stations, r->getDestination());
        if (from && to) g.addEdge(from->getId(), to->getId(), r->getTicketPrice(), r.get());
    }
    return g;
}

Station* askStation(const Data& d, const char* prompt) {
    const std::string name = core::io::inputLine(std::cin, prompt, "Station::name");
    Station* s = findStationByName(d.stations, name);
    if (!s) std::cout << "Станция «" << name << "» не найдена.\n";
    return s;
}

void buyTicket(Data& d) {
    printByKind(d.stations, "Станций пока нет.");
    Station* from = askStation(d, "Откуда: ");
    if (!from) return;
    Station* to = askStation(d, "Куда: ");
    if (!to) return;
    if (from == to) {
        std::cout << "Станции отправления и прибытия совпадают.\n";
        return;
    }

    const RouteGraph g = buildGraph(d);
    const int mode = core::io::inputInt(std::cin, "Критерий (1 - дешевле, 2 - меньше пересадок): ",
                                        "menu::mode", 1, 2);
    const auto path = (mode == 1) ? containers::dijkstra(g, from->getId(), to->getId())
                                  : containers::bfsPath(g, from->getId(), to->getId());
    if (!path.found) {
        std::cout << "Путь между станциями не найден.\n";
        return;
    }

    std::cout << "Найденный путь (" << path.edges.size() << " рейс.):\n";
    path.edges.front()->printTableHeader(std::cout);
    std::cout << '\n';
    double pricePerTicket = 0.0;
    for (const Route* r : path.edges) {
        std::cout << *r << '\n';
        pricePerTicket += r->getTicketPrice();
    }

    const int count = core::io::inputInt(std::cin, "Количество билетов: ", "Route::bookSeats", 1);
    for (const Route* r : path.edges) {
        if (!r->hasFreeSeats(count)) {
            std::cout << "Недостаточно мест на рейсе ID " << r->getId() << ".\n";
            return;
        }
    }
    for (Route* r : path.edges) r->bookSeats(count);

    std::cout << "Куплено билетов: " << count << ". Итого: "
              << core::io::formatDouble(pricePerTicket * count, 2) << '\n';
}

void buyerMenu(Data& d) {
    while (true) {
        std::cout << "\n--- Покупатель ---\n"
                     "1. Показать расписание\n2. Показать станции\n3. Купить билет\n0. Назад\n";
        try {
            switch (core::io::inputInt(std::cin, "Выбор: ", "menu::buyer", 0, 3)) {
                case 1: printRoutes(d.routes); break;
                case 2: printByKind(d.stations, "Станций пока нет."); break;
                case 3: buyTicket(d); break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}

// ---------- Файлы ----------

void saveAll(const Data& d, const ScheduleStorage& store) {
    store.saveTrainsText(d.trains);
    store.saveStationsText(d.stations);
    store.saveRoutesText(d.routes);
    std::cout << "Данные сохранены в папку data/.\n";
}

void loadAll(Data& d, const ScheduleStorage& store) {
    Data fresh;
    fresh.trains = store.loadTrainsText();
    fresh.stations = store.loadStationsText(makeStation);
    fresh.routes = store.loadRoutesText(fresh.trains);
    d = std::move(fresh);
    std::cout << "Загружено: поездов " << d.trains.size() << ", станций " << d.stations.size()
              << ", маршрутов " << d.routes.size() << ".\n";
}

} // namespace

int main() {
    core::io::setupUtf8Console();
    std::cout << std::unitbuf;
    std::cin.tie(&std::cout);

    Data data;
    const ScheduleStorage store("data", makeTrain, makeRoute);

    while (true) {
        std::cout << "\n=== Расписание поездов ===\n"
                     "1. Войти как покупатель\n2. Войти как администратор\n"
                     "3. Сохранить данные\n4. Загрузить данные\n0. Выход\n";
        try {
            switch (core::io::inputInt(std::cin, "Выбор: ", "menu::main", 0, 4)) {
                case 1: buyerMenu(data); break;
                case 2: adminMenu(data); break;
                case 3: saveAll(data, store); break;
                case 4: loadAll(data, store); break;
                case 0: return 0;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}