// src/main.cpp
#include <algorithm>
#include <iostream>
#include <memory>
#include <numeric>
#include <string>
#include <utility>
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
#include "domain/trains/CommuterTrain.hpp"
#include "domain/trains/ExpressMailTrain.hpp"
#include "domain/trains/FreightTrain.hpp"
#include "domain/trains/HeavyCargoTrain.hpp"
#include "domain/trains/HighSpeedTrain.hpp"
#include "domain/trains/LongDistanceTrain.hpp"
#include "domain/trains/PassengerTrain.hpp"
#include "domain/trains/PostalTrain.hpp"
#include "domain/users/Admin.hpp"
#include "domain/users/Client.hpp"
#include "storage/ScheduleStorage.hpp"

using namespace domain;
using storage::ScheduleStorage;

namespace {

using TrainList = ScheduleStorage::TrainList;
using StationList = ScheduleStorage::StationList;
using RouteList = ScheduleStorage::RouteList;
using PersonList = ScheduleStorage::PersonList;
using RouteGraph = containers::Graph<Station*, Route*>;
using RoutePath = containers::PathResult<Route*>;

struct Data {
    TrainList trains;
    StationList stations;
    RouteList routes;
    PersonList users;
};

struct RouteRow {
    const Route* route;
    double price;
};

// ====================== Ввод ======================

int menuChoice(const char* context, int maxValue) {
    return core::io::inputInt(std::cin, "Выбор: ", context, 0, maxValue);
}

int askId(const char* prompt, const char* context) {
    return core::io::inputInt(std::cin, prompt, context, 1);
}

// ====================== Фабрики ======================

std::unique_ptr<Train> makeTrain(int tag) {
    switch (static_cast<TrainKind>(tag)) {
        case TrainKind::Passenger:    return std::make_unique<PassengerTrain>();
        case TrainKind::Freight:      return std::make_unique<FreightTrain>();
        case TrainKind::Commuter:     return std::make_unique<CommuterTrain>();
        case TrainKind::LongDistance: return std::make_unique<LongDistanceTrain>();
        case TrainKind::HeavyCargo:   return std::make_unique<HeavyCargoTrain>();
        case TrainKind::Postal:       return std::make_unique<PostalTrain>();
        case TrainKind::HighSpeed:    return std::make_unique<HighSpeedTrain>();
        case TrainKind::ExpressMail:  return std::make_unique<ExpressMailTrain>();
        default: return nullptr;
    }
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

std::unique_ptr<Person> makePerson(int tag) {
    switch (static_cast<PersonRole>(tag)) {
        case PersonRole::Admin:  return std::make_unique<Admin>();
        case PersonRole::Client: return std::make_unique<Client>();
    }
    return nullptr;
}

// Ввод по конкретному типу: оператор >> выбирается по статическому типу
template <typename Base, typename T>
std::unique_ptr<Base> readAs() {
    auto item = std::make_unique<T>();
    std::cin >> *item;
    return item;
}

std::unique_ptr<Train> readTrain(TrainKind kind) {
    switch (kind) {
        case TrainKind::Passenger:    return readAs<Train, PassengerTrain>();
        case TrainKind::Freight:      return readAs<Train, FreightTrain>();
        case TrainKind::Commuter:     return readAs<Train, CommuterTrain>();
        case TrainKind::LongDistance: return readAs<Train, LongDistanceTrain>();
        case TrainKind::HeavyCargo:   return readAs<Train, HeavyCargoTrain>();
        case TrainKind::Postal:       return readAs<Train, PostalTrain>();
        case TrainKind::HighSpeed:    return readAs<Train, HighSpeedTrain>();
        case TrainKind::ExpressMail:  return readAs<Train, ExpressMailTrain>();
        default: return nullptr;
    }
}

std::unique_ptr<Route> readRoute(RouteKind kind) {
    if (kind == RouteKind::Stopping) return readAs<Route, StoppingRoute>();
    return readAs<Route, PassThroughRoute>();
}

// ====================== Вывод ======================

void printTrain(std::ostream& os, const Train& t) {
    switch (t.kind()) {
        case TrainKind::Passenger:    os << static_cast<const PassengerTrain&>(t); break;
        case TrainKind::Freight:      os << static_cast<const FreightTrain&>(t); break;
        case TrainKind::Commuter:     os << static_cast<const CommuterTrain&>(t); break;
        case TrainKind::LongDistance: os << static_cast<const LongDistanceTrain&>(t); break;
        case TrainKind::HeavyCargo:   os << static_cast<const HeavyCargoTrain&>(t); break;
        case TrainKind::Postal:       os << static_cast<const PostalTrain&>(t); break;
        case TrainKind::HighSpeed:    os << static_cast<const HighSpeedTrain&>(t); break;
        case TrainKind::ExpressMail:  os << static_cast<const ExpressMailTrain&>(t); break;
        default: os << t; break;
    }
}

void printRoute(std::ostream& os, const Route& r) {
    if (r.kind() == RouteKind::Stopping) os << static_cast<const StoppingRoute&>(r);
    else os << static_cast<const PassThroughRoute&>(r);
}

void printUser(std::ostream& os, const Person& p) {
    if (p.role() == PersonRole::Client) os << static_cast<const Client&>(p);
    else os << p;
}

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

void printTrains(const TrainList& trains) {
    printByKind(trains, "Список поездов пуст.", printTrain);
}

void printStations(const StationList& stations) {
    printByKind(stations, "Список станций пуст.",
                [](std::ostream& os, const Station& s) { os << s; });
}

void printUsers(const PersonList& users) {
    printByKind(users, "Пользователей нет.", printUser);
}

void printRoutes(const RouteList& routes) {
    if (routes.empty()) {
        std::cout << "Расписание пусто.\n";
        return;
    }
    for (RouteKind k : {RouteKind::Stopping, RouteKind::PassThrough}) {
        bool header = false;
        for (const auto& r : routes) {
            if (r->kind() != k) continue;
            if (!header) {
                std::cout << (k == RouteKind::Stopping ? "Остановочные рейсы:\n" : "Проходные рейсы:\n");
                r->printTableHeader(std::cout);
                std::cout << '\n';
                header = true;
            }
            printRoute(std::cout, *r);
            std::cout << '\n';
        }
    }
}

// Краткая таблица для отсортированных и найденных рейсов (общие столбцы всех видов)
void printRows(const std::vector<RouteRow>& rows) {
    if (rows.empty()) {
        std::cout << "Подходящих рейсов нет.\n";
        return;
    }
    std::cout << '|';
    core::io::printCell(std::cout, "ID", 5);
    core::io::printCell(std::cout, "Тип", 13);
    core::io::printCell(std::cout, "Откуда", 16);
    core::io::printCell(std::cout, "Куда", 16);
    core::io::printCell(std::cout, "Дата", 11);
    core::io::printCell(std::cout, "Время", 6);
    core::io::printCell(std::cout, "Цена", 9);
    core::io::printCell(std::cout, "Места", 9);
    std::cout << '\n';
    for (const auto& row : rows) {
        const Route& r = *row.route;
        std::cout << '|';
        core::io::printCell(std::cout, std::to_string(r.getId()), 5);
        core::io::printCell(std::cout,
                            r.kind() == RouteKind::Stopping ? "остановочный" : "проходной", 13);
        core::io::printCell(std::cout, r.getOrigin(), 16);
        core::io::printCell(std::cout, r.getDestination(), 16);
        core::io::printCell(std::cout, r.getDepartureDate(), 11);
        core::io::printCell(std::cout, r.getDepartureTime(), 6);
        core::io::printCell(std::cout, core::io::formatDouble(row.price, 2), 9);
        core::io::printCell(std::cout,
                            r.isSeatAccounting()
                                ? std::to_string(r.getFreeSeats()) + "/" + std::to_string(r.getTotalSeats())
                                : std::string("-"), 9);
        std::cout << '\n';
    }
}

// Полная цепочка станций рейса; [x] - остановка, ( ) - проезд без остановки
void printRouteStations(const Route& r) {
    std::cout << "Рейс " << r.getId() << ": ";
    const auto& st = r.getStations();
    for (std::size_t i = 0; i < st.size(); ++i) {
        if (i) std::cout << " -> ";
        std::cout << (r.stopsAt(i) ? "[" : "(") << st[i]->getName() << (r.stopsAt(i) ? "]" : ")");
    }
    std::cout << '\n';
}

// ====================== Поиск ======================

template <typename List>
auto* findById(const List& list, int id) {
    for (const auto& item : list) {
        if (item->getId() == id) return item.get();
    }
    return static_cast<decltype(list.front().get())>(nullptr);
}

template <typename List>
auto findIterator(List& list, int id) {
    return std::find_if(list.begin(), list.end(),
                        [id](const auto& item) { return item->getId() == id; });
}

Station* findStationByName(const StationList& stations, const std::string& name) {
    for (const auto& s : stations) {
        if (s->getName() == name) return s.get();
    }
    return nullptr;
}

Person* findUserByLogin(const PersonList& users, const std::string& login) {
    for (const auto& u : users) {
        if (u->getLogin() == login) return u.get();
    }
    return nullptr;
}

bool routeUsesTrain(const RouteList& routes, int trainId) {
    return std::any_of(routes.begin(), routes.end(),
                       [trainId](const auto& r) { return r->getPendingTrainId() == trainId; });
}

bool routeUsesStation(const RouteList& routes, int stationId) {
    const auto& ids = [](const auto& r) -> const std::vector<int>& { return r->getPendingStationIds(); };
    return std::any_of(routes.begin(), routes.end(), [&](const auto& r) {
        const auto& list = ids(r);
        return std::find(list.begin(), list.end(), stationId) != list.end();
    });
}

int nextUserId(const PersonList& users) {
    int maxId = 0;
    for (const auto& u : users) maxId = std::max(maxId, u->getId());
    return maxId + 1;
}

// После замены поезда или станции указатели в рейсах нужно восстановить по ID
void rebindRoutes(Data& d) {
    for (auto& r : d.routes) {
        Train* train = findById(d.trains, r->getPendingTrainId());
        if (train) r->bindTrain(train);

        std::vector<Station*> list;
        bool complete = true;
        for (int id : r->getPendingStationIds()) {
            Station* s = findById(d.stations, id);
            if (!s) { complete = false; break; }
            list.push_back(s);
        }
        if (complete) r->bindStations(list);
    }
}

Route* askRoute(const Data& d) {
    const int id = askId("ID рейса: ", "Route::id");
    Route* r = findById(d.routes, id);
    if (!r) std::cout << "Рейс не найден.\n";
    return r;
}

Station* askStation(const Data& d, const char* prompt) {
    const std::string name = core::io::inputLine(std::cin, prompt, "Station::name");
    Station* s = findStationByName(d.stations, name);
    if (!s) std::cout << "Станция «" << name << "» не найдена.\n";
    return s;
}

// Единственное место, где считается цена участка для билета
double segmentPrice(const Route& r, std::size_t from, std::size_t to) {
    return r.priceBetween(from, to);
}

// ====================== Администратор: поезда ======================

TrainKind askTrainKind() {
    std::cout << "Типы поездов:\n"
                 "1. Пассажирский\n2. Грузовой\n3. Пригородный\n4. Дальнего следования\n"
                 "5. Тяжеловесный грузовой\n6. Почтовый\n7. Скоростной\n8. Ускоренный почтовый\n";
    return static_cast<TrainKind>(
        core::io::inputInt(std::cin, "Тип поезда: ", "menu::trainType", 1, 8));
}

void addTrain(Data& d) {
    auto train = readTrain(askTrainKind());
    if (!train) return;
    if (findById(d.trains, train->getId())) {
        throw core::ValidationException("Поезд с таким ID уже существует",
                                        core::ErrorCode::ValueOutOfRange, "Train::id");
    }
    d.trains.push_back(std::move(train));
    std::cout << "Поезд добавлен.\n";
}

void editTrain(Data& d) {
    const int id = askId("ID поезда для изменения: ", "Train::id");
    auto it = findIterator(d.trains, id);
    if (it == d.trains.end()) {
        std::cout << "Поезд не найден.\n";
        return;
    }
    std::cout << "Введите новые данные того же типа. ID должен остаться " << id << ".\n";
    auto fresh = readTrain((*it)->kind());
    if (!fresh || fresh->getId() != id) {
        throw core::ValidationException("ID поезда при изменении менять нельзя",
                                        core::ErrorCode::ValueOutOfRange, "Train::id");
    }
    *it = std::move(fresh);
    rebindRoutes(d);
    std::cout << "Поезд изменён.\n";
}

void removeTrain(Data& d) {
    const int id = askId("ID поезда для удаления: ", "Train::id");
    if (routeUsesTrain(d.routes, id)) {
        std::cout << "Нельзя удалить: поезд используется в расписании.\n";
        return;
    }
    auto it = findIterator(d.trains, id);
    if (it == d.trains.end()) {
        std::cout << "Поезд не найден.\n";
        return;
    }
    d.trains.erase(it);
    std::cout << "Поезд удалён.\n";
}

void trainsMenu(Data& d) {
    while (true) {
        std::cout << "\n--- Поезда ---\n1. Показать\n2. Добавить\n3. Изменить\n4. Удалить\n0. Назад\n";
        try {
            switch (menuChoice("menu::trains", 4)) {
                case 1: printTrains(d.trains); break;
                case 2: addTrain(d); break;
                case 3: editTrain(d); break;
                case 4: removeTrain(d); break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}

// ====================== Администратор: станции ======================

std::unique_ptr<Station> readStation(int type) {
    std::unique_ptr<Station> station = makeStation(type);
    if (station) std::cin >> *station;
    return station;
}

void addStation(Data& d) {
    const int type = core::io::inputInt(std::cin, "Тип станции (1 - пассажирская, 2 - грузовая): ",
                                        "menu::stationType", 1, 2);
    auto station = readStation(type);
    if (findById(d.stations, station->getId()) ||
        findStationByName(d.stations, station->getName())) {
        throw core::ValidationException("Станция с таким ID или названием уже существует",
                                        core::ErrorCode::ValueOutOfRange, "Station::id");
    }
    d.stations.push_back(std::move(station));
    std::cout << "Станция добавлена.\n";
}

void editStation(Data& d) {
    const int id = askId("ID станции для изменения: ", "Station::id");
    auto it = findIterator(d.stations, id);
    if (it == d.stations.end()) {
        std::cout << "Станция не найдена.\n";
        return;
    }
    std::cout << "Введите новые данные того же типа. ID должен остаться " << id << ".\n";
    auto fresh = readStation(static_cast<int>((*it)->kind()));
    if (fresh->getId() != id) {
        throw core::ValidationException("ID станции при изменении менять нельзя",
                                        core::ErrorCode::ValueOutOfRange, "Station::id");
    }
    Station* sameName = findStationByName(d.stations, fresh->getName());
    if (sameName && sameName->getId() != id) {
        throw core::ValidationException("Станция с таким названием уже существует",
                                        core::ErrorCode::ValueOutOfRange, "Station::name");
    }
    *it = std::move(fresh);
    rebindRoutes(d);
    std::cout << "Станция изменена.\n";
}

void removeStation(Data& d) {
    const int id = askId("ID станции для удаления: ", "Station::id");
    auto it = findIterator(d.stations, id);
    if (it == d.stations.end()) {
        std::cout << "Станция не найдена.\n";
        return;
    }
    if (routeUsesStation(d.routes, id)) {
        std::cout << "Нельзя удалить: станция используется в расписании.\n";
        return;
    }
    d.stations.erase(it);
    std::cout << "Станция удалена.\n";
}

void stationsMenu(Data& d) {
    while (true) {
        std::cout << "\n--- Станции ---\n1. Показать\n2. Добавить\n3. Изменить\n4. Удалить\n0. Назад\n";
        try {
            switch (menuChoice("menu::stations", 4)) {
                case 1: printStations(d.stations); break;
                case 2: addStation(d); break;
                case 3: editStation(d); break;
                case 4: removeStation(d); break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}

// ====================== Администратор: рейсы ======================

void addRoute(Data& d) {
    if (d.trains.empty() || d.stations.size() < 2) {
        std::cout << "Для рейса нужны хотя бы один поезд и две станции.\n";
        return;
    }
    printStations(d.stations);
    printTrains(d.trains);

    const int type = core::io::inputInt(std::cin, "Тип рейса (1 - остановочный, 2 - проходной): ",
                                        "menu::routeType", 1, 2);
    auto route = readRoute(type == 1 ? RouteKind::Stopping : RouteKind::PassThrough);

    if (findById(d.routes, route->getId())) {
        throw core::ValidationException("Рейс с таким ID уже существует",
                                        core::ErrorCode::ValueOutOfRange, "Route::id");
    }
    Train* train = findById(d.trains, route->getPendingTrainId());
    if (!train) {
        throw core::StorageException("Поезд с указанным ID не найден",
                                     core::ErrorCode::NotFound, "Route::train");
    }
    std::vector<Station*> list;
    for (int id : route->getPendingStationIds()) {
        Station* s = findById(d.stations, id);
        if (!s) {
            throw core::StorageException("Станция с ID " + std::to_string(id) + " не найдена",
                                         core::ErrorCode::NotFound, "Route::stations");
        }
        list.push_back(s);
    }
    route->bindTrain(train);
    route->bindStations(list);
    printRouteStations(*route);
    d.routes.push_back(std::move(route));
    std::cout << "Рейс добавлен в расписание.\n";
}

void editRoute(Data& d) {
    Route* r = askRoute(d);
    if (!r) return;

    std::cout << "Что изменить:\n1. Дату\n2. Время\n3. Цену\n4. Число мест\n"
                 "5. Поезд\n6. Цепочку станций\n0. Отмена\n";
    switch (menuChoice("menu::editRoute", 6)) {
        case 1:
            r->setDepartureDate(core::io::inputLine(std::cin, "Новая дата (ГГГГ-ММ-ДД): ",
                                                    "Route::departureDate"));
            break;
        case 2:
            r->setDepartureTime(core::io::inputLine(std::cin, "Новое время (ЧЧ:ММ): ",
                                                    "Route::departureTime"));
            break;
        case 3:
            r->setTicketPrice(core::io::inputDouble(std::cin, "Новая цена (весь рейс): ",
                                                    "Route::ticketPrice", 0.0));
            break;
        case 4: {
            if (!r->isSeatAccounting()) {
                std::cout << "На этом рейсе места не учитываются.\n";
                return;
            }
            const int booked = r->getTotalSeats() - r->getFreeSeats();
            const int total = core::io::inputInt(std::cin, "Новое число мест: ", "Route::totalSeats", 1);
            if (total < booked) {
                throw core::ValidationException("Мест меньше, чем уже куплено",
                                                core::ErrorCode::ValueOutOfRange, "Route::totalSeats");
            }
            r->setTotalSeats(total);
            r->setFreeSeats(total - booked);
            break;
        }
        case 5: {
            printTrains(d.trains);
            Train* train = findById(d.trains, askId("ID нового поезда: ", "Route::trainId"));
            if (!train) {
                throw core::StorageException("Поезд не найден", core::ErrorCode::NotFound, "Route::train");
            }
            r->setTrain(train);
            break;
        }
        case 6: {
            printStations(d.stations);
            const int count = core::io::inputInt(std::cin, "Сколько станций (минимум 2): ",
                                                 "Route::stations", 2);
            std::vector<Station*> list;
            for (int i = 0; i < count; ++i) {
                const std::string prompt = "ID станции №" + std::to_string(i + 1) + ": ";
                Station* s = findById(d.stations, askId(prompt.c_str(), "Route::stationId"));
                if (!s) {
                    throw core::StorageException("Станция не найдена",
                                                 core::ErrorCode::NotFound, "Route::stations");
                }
                list.push_back(s);
            }
            r->setStations(list);
            break;
        }
        default: return;
    }
    std::cout << "Рейс изменён.\n";
}

void removeRoute(Data& d) {
    const int id = askId("ID рейса для удаления: ", "Route::id");
    auto it = findIterator(d.routes, id);
    if (it == d.routes.end()) {
        std::cout << "Рейс не найден.\n";
        return;
    }
    d.routes.erase(it);
    std::cout << "Рейс удалён.\n";
}

void routesMenu(Data& d) {
    while (true) {
        std::cout << "\n--- Рейсы ---\n1. Показать\n2. Добавить\n3. Изменить\n4. Удалить\n0. Назад\n";
        try {
            switch (menuChoice("menu::routes", 4)) {
                case 1: printRoutes(d.routes); break;
                case 2: addRoute(d); break;
                case 3: editRoute(d); break;
                case 4: removeRoute(d); break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}

// ====================== Пользователи ======================

std::unique_ptr<Person> readUser(Data& d, PersonRole role) {
    const std::string name = core::io::inputLine(std::cin, "Имя: ", "Person::name");
    const std::string login = core::io::inputLine(std::cin, "Логин: ", "Person::login");
    const std::string password = core::io::inputLine(std::cin, "Пароль: ", "Person::password");
    if (findUserByLogin(d.users, login)) {
        throw core::ValidationException("Пользователь с таким логином уже существует",
                                        core::ErrorCode::ValueOutOfRange, "Person::login");
    }
    const int id = nextUserId(d.users);
    if (role == PersonRole::Admin) return std::make_unique<Admin>(id, name, login, password);

    const double balance = core::io::inputDouble(std::cin, "Начальный баланс: ", "Client::balance", 0.0);
    return std::make_unique<Client>(id, name, login, password, balance);
}

void removeUser(Data& d, const Person& self) {
    const int id = askId("ID пользователя для удаления: ", "Person::id");
    auto it = findIterator(d.users, id);
    if (it == d.users.end()) {
        std::cout << "Пользователь не найден.\n";
        return;
    }
    if (id == self.getId()) {
        std::cout << "Нельзя удалить самого себя.\n";
        return;
    }
    d.users.erase(it);
    std::cout << "Пользователь удалён.\n";
}

void topUpClient(Data& d) {
    Person* p = findById(d.users, askId("ID клиента: ", "Person::id"));
    if (!p || p->role() != PersonRole::Client) {
        std::cout << "Клиент не найден.\n";
        return;
    }
    auto& client = static_cast<Client&>(*p);
    const double amount = core::io::inputDouble(std::cin, "Сумма пополнения: ", "Client::balance", 0.0);
    client.setBalance(client.getBalance() + amount);
    std::cout << "Баланс: " << core::io::formatDouble(client.getBalance(), 2) << '\n';
}

void usersMenu(Data& d, const Person& self) {
    while (true) {
        std::cout << "\n--- Пользователи ---\n1. Показать\n2. Добавить администратора\n"
                     "3. Добавить клиента\n4. Удалить\n5. Пополнить баланс клиента\n0. Назад\n";
        try {
            switch (menuChoice("menu::users", 5)) {
                case 1: printUsers(d.users); break;
                case 2: d.users.push_back(readUser(d, PersonRole::Admin)); std::cout << "Добавлен.\n"; break;
                case 3: d.users.push_back(readUser(d, PersonRole::Client)); std::cout << "Добавлен.\n"; break;
                case 4: removeUser(d, self); break;
                case 5: topUpClient(d); break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}

// ====================== Просмотр и поиск (оба) ======================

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
    printRoute(std::cout, *r);
    std::cout << '\n';
    printRouteStations(*r);
    if (r->getTrain()) {
        std::cout << "Поезд:\n";
        r->getTrain()->printTableHeader(std::cout);
        std::cout << '\n';
        printTrain(std::cout, *r->getTrain());
        std::cout << '\n';
    }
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

void browseMenu(const Data& d) {
    while (true) {
        std::cout << "\n--- Просмотр и поиск ---\n"
                     "1. Все рейсы (по видам)\n2. Расписание по дате и времени\n"
                     "3. Рейсы по возрастанию цены\n4. Рейсы по числу свободных мест\n"
                     "5. Подробно о рейсе\n6. Прямые рейсы между станциями\n"
                     "7. Рейсы через станцию\n8. Рейсы на дату\n"
                     "9. Станции\n10. Поезда\n0. Назад\n";
        try {
            switch (core::io::inputInt(std::cin, "Выбор: ", "menu::browse", 0, 10)) {
                case 1: printRoutes(d.routes); break;
                case 2: printSorted(d, 1); break;
                case 3: printSorted(d, 2); break;
                case 4: printSorted(d, 3); break;
                case 5: showRouteDetails(d); break;
                case 6: findDirectRoutes(d); break;
                case 7: findRoutesThroughStation(d); break;
                case 8: findRoutesByDate(d); break;
                case 9: printStations(d.stations); break;
                case 10: printTrains(d.trains); break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}

// ====================== Статистика (админ) ======================

void printStatistics(const Data& d) {
    std::cout << "Поездов: " << d.trains.size() << ", станций: " << d.stations.size()
              << ", рейсов: " << d.routes.size() << ", пользователей: " << d.users.size() << '\n';
    if (d.routes.empty()) return;

    const double sum = std::accumulate(d.routes.begin(), d.routes.end(), 0.0,
        [](double acc, const auto& r) { return acc + r->getTicketPrice(); });
    const auto [minIt, maxIt] = std::minmax_element(d.routes.begin(), d.routes.end(),
        [](const auto& a, const auto& b) { return a->getTicketPrice() < b->getTicketPrice(); });

    int total = 0;
    int freeSeats = 0;
    for (const auto& r : d.routes) {
        if (!r->isSeatAccounting()) continue;
        total += r->getTotalSeats();
        freeSeats += r->getFreeSeats();
    }
    const auto stopping = std::count_if(d.routes.begin(), d.routes.end(),
        [](const auto& r) { return r->kind() == RouteKind::Stopping; });

    std::cout << "Остановочных рейсов: " << stopping
              << ", проходных: " << d.routes.size() - static_cast<std::size_t>(stopping) << '\n'
              << "Цена рейса: средняя " << core::io::formatDouble(sum / d.routes.size(), 2)
              << ", минимальная " << core::io::formatDouble((*minIt)->getTicketPrice(), 2)
              << ", максимальная " << core::io::formatDouble((*maxIt)->getTicketPrice(), 2) << '\n'
              << "Места (там, где ведётся учёт): занято " << total - freeSeats << " из " << total << '\n';
}

// ====================== Граф и алгоритмы ======================

// Ребро графа - участок рейса между двумя станциями, где поезд останавливается.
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

enum class SearchMode { Cheapest = 1, FewestSegments = 2 };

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

void graphMenu(const Data& d) {
    while (true) {
        std::cout << "\n--- Поиск пути (алгоритмы графа) ---\n"
                     "1. Самый дешёвый путь (Дейкстра)\n2. Путь с минимумом участков (поиск в ширину)\n"
                     "3. Сравнить оба алгоритма\n4. Станции, достижимые из выбранной\n"
                     "5. Проверить достижимость\n0. Назад\n";
        try {
            switch (menuChoice("menu::graph", 5)) {
                case 1: findOptimalPath(d, SearchMode::Cheapest); break;
                case 2: findOptimalPath(d, SearchMode::FewestSegments); break;
                case 3: compareAlgorithms(d); break;
                case 4: showReachable(d); break;
                case 5: checkReachability(d); break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}

// ====================== Клиент ======================

void buyTicket(Data& d, Client& client) {
    printStations(d.stations);
    const Station *from = nullptr, *to = nullptr;
    if (!askStationPair(d, from, to)) return;

    const RouteGraph g = buildGraph(d);
    const auto mode = static_cast<SearchMode>(core::io::inputInt(
        std::cin, "Критерий (1 - дешевле, 2 - меньше пересадок): ", "menu::mode", 1, 2));
    const auto path = findPath(g, mode, from->getId(), to->getId());
    if (!path.found) {
        std::cout << "Путь между станциями не найден.\n";
        return;
    }
    const double perTicket = printPath(path);

    const int count = core::io::inputInt(std::cin, "Количество билетов: ", "Route::bookSeats", 1);
    for (const Route* r : path.edges) {
        if (!r->hasFreeSeats(count)) {
            std::cout << "Недостаточно мест на рейсе ID " << r->getId() << ".\n";
            return;
        }
    }
    const double total = perTicket * count;
    std::cout << "К оплате: " << core::io::formatDouble(total, 2)
              << ", баланс: " << core::io::formatDouble(client.getBalance(), 2) << '\n';
    if (client.getBalance() < total) {
        std::cout << "Недостаточно средств.\n";
        return;
    }
    if (!core::io::inputBool(std::cin, "Подтвердить покупку (1 - да, 0 - нет): ", "menu::confirm")) {
        std::cout << "Покупка отменена.\n";
        return;
    }
    for (Route* r : path.edges) r->bookSeats(count);
    client.setBalance(client.getBalance() - total);
    std::cout << "Куплено билетов: " << count << ". Остаток на балансе: "
              << core::io::formatDouble(client.getBalance(), 2) << '\n';
}

void clientBalance(Client& client) {
    std::cout << "Баланс: " << core::io::formatDouble(client.getBalance(), 2) << '\n';
    if (!core::io::inputBool(std::cin, "Пополнить (1 - да, 0 - нет): ", "menu::topUp")) return;
    const double amount = core::io::inputDouble(std::cin, "Сумма пополнения: ", "Client::balance", 0.0);
    client.setBalance(client.getBalance() + amount);
    std::cout << "Баланс: " << core::io::formatDouble(client.getBalance(), 2) << '\n';
}

void clientMenu(Data& d, Client& client) {
    while (true) {
        std::cout << "\n--- Клиент: " << client.getName() << " ---\n"
                     "1. Просмотр и поиск рейсов\n2. Поиск пути (алгоритмы графа)\n"
                     "3. Купить билет\n4. Баланс\n0. Выйти из аккаунта\n";
        try {
            switch (menuChoice("menu::client", 4)) {
                case 1: browseMenu(d); break;
                case 2: graphMenu(d); break;
                case 3: buyTicket(d, client); break;
                case 4: clientBalance(client); break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}

// ====================== Файлы ======================

void saveAll(const Data& d, const ScheduleStorage& store) {
    store.saveTrainsText(d.trains);
    store.saveStationsText(d.stations);
    store.saveRoutesText(d.routes);
    store.savePersonsText(d.users);
    std::cout << "Данные сохранены в папку data/.\n";
}

void loadAll(Data& d, const ScheduleStorage& store) {
    Data fresh;
    fresh.trains = store.loadTrainsText();
    fresh.stations = store.loadStationsText(makeStation);
    fresh.routes = store.loadRoutesText(fresh.trains, fresh.stations);
    fresh.users = store.loadPersonsText(makePerson);
    d = std::move(fresh);
    std::cout << "Загружено: поездов " << d.trains.size() << ", станций " << d.stations.size()
              << ", рейсов " << d.routes.size() << ", пользователей " << d.users.size() << ".\n";
}

void ensureDefaultAdmin(Data& d) {
    const bool hasAdmin = std::any_of(d.users.begin(), d.users.end(),
        [](const auto& u) { return u->role() == PersonRole::Admin; });
    if (hasAdmin) return;
    d.users.push_back(std::make_unique<Admin>(nextUserId(d.users), "Администратор", "admin", "admin"));
    std::cout << "Создан администратор по умолчанию: логин admin, пароль admin.\n";
}

// ====================== Администратор ======================

// Возвращает true, если данные были перезагружены и сессию нужно завершить
bool adminMenu(Data& d, const Person& self, const ScheduleStorage& store) {
    while (true) {
        std::cout << "\n--- Администратор: " << self.getName() << " ---\n"
                     "1. Поезда\n2. Станции\n3. Рейсы\n4. Пользователи\n"
                     "5. Просмотр и поиск\n6. Поиск пути (алгоритмы графа)\n7. Статистика\n"
                     "8. Сохранить данные\n9. Загрузить данные\n0. Выйти из аккаунта\n";
        try {
            switch (menuChoice("menu::admin", 9)) {
                case 1: trainsMenu(d); break;
                case 2: stationsMenu(d); break;
                case 3: routesMenu(d); break;
                case 4: usersMenu(d, self); break;
                case 5: browseMenu(d); break;
                case 6: graphMenu(d); break;
                case 7: printStatistics(d); break;
                case 8: saveAll(d, store); break;
                case 9:
                    loadAll(d, store);
                    ensureDefaultAdmin(d);
                    std::cout << "Данные заменены, войдите заново.\n";
                    return true;
                case 0: return false;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}

// ====================== Вход ======================

Person* authenticate(const Data& d, PersonRole role) {
    const std::string login = core::io::inputLine(std::cin, "Логин: ", "Login::login");
    const std::string password = core::io::inputLine(std::cin, "Пароль: ", "Login::password");
    Person* user = findUserByLogin(d.users, login);
    if (!user || !user->checkPassword(password)) {
        std::cout << "Неверный логин или пароль.\n";
        return nullptr;
    }
    if (user->role() != role) {
        std::cout << (role == PersonRole::Admin ? "Этот аккаунт не администратор.\n"
                                                : "Этот аккаунт не клиент.\n");
        return nullptr;
    }
    return user;
}

} // namespace

int main() {
    core::io::setupUtf8Console();
    std::cout << std::unitbuf;
    std::cin.tie(&std::cout);

    Data data;
    const ScheduleStorage store("data", makeTrain, makeRoute);

    try {
        loadAll(data, store);
    } catch (const std::exception& ex) {
        std::cout << "Данные не загружены: " << ex.what() << '\n';
    }
    ensureDefaultAdmin(data);

    while (true) {
        std::cout << "\n=== Расписание поездов ===\n"
                     "1. Войти как клиент\n2. Войти как администратор\n"
                     "3. Регистрация клиента\n0. Выход\n";
        try {
            switch (menuChoice("menu::main", 3)) {
                case 1: {
                    Person* user = authenticate(data, PersonRole::Client);
                    if (user) clientMenu(data, static_cast<Client&>(*user));
                    break;
                }
                case 2: {
                    Person* user = authenticate(data, PersonRole::Admin);
                    if (user) adminMenu(data, *user, store);
                    break;
                }
                case 3:
                    data.users.push_back(readUser(data, PersonRole::Client));
                    std::cout << "Регистрация завершена, войдите как клиент.\n";
                    break;
                case 0:
                    if (core::io::inputBool(std::cin, "Сохранить данные перед выходом (1 - да, 0 - нет): ",
                                            "menu::saveOnExit")) {
                        saveAll(data, store);
                    }
                    return 0;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}