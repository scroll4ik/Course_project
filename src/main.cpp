// src/main.cpp
#include <algorithm>
#include <iostream>
#include <memory>
#include <numeric>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "app/ActionLog.hpp"
#include "core/containers/Graph.hpp"
#include "core/containers/GraphAlgorithms.hpp"
#include "core/exceptions/Exceptions.hpp"
#include "core/io/ConsoleEncoding.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"
#include "domain/routes/ExpressCommuterRoute.hpp"
#include "domain/routes/HighSpeedRoute.hpp"
#include "domain/routes/NightRoute.hpp"
#include "domain/routes/ZoneCommuterRoute.hpp"
#include "domain/stations/HaltStation.hpp"
#include "domain/stations/TerminalStation.hpp"
#include "domain/users/Admin.hpp"
#include "domain/users/Client.hpp"
#include "storage/ScheduleStorage.hpp"

using namespace domain;
using storage::ScheduleStorage;

namespace {

using StationList = ScheduleStorage::StationList;
using RouteList = ScheduleStorage::RouteList;
using PersonList = ScheduleStorage::PersonList;
using RouteGraph = containers::Graph<Station*, Route*>;
using RoutePath = containers::PathResult<Route*>;

struct Data {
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

std::unique_ptr<Station> makeStation(int tag) {
    switch (static_cast<StationKind>(tag)) {
        case StationKind::Terminal: return std::make_unique<TerminalStation>();
        case StationKind::Halt:     return std::make_unique<HaltStation>();
    }
    return nullptr;
}

std::unique_ptr<Route> makeRoute(int tag) {
    switch (static_cast<RouteKind>(tag)) {
        case RouteKind::Commuter:        return std::make_unique<CommuterRoute>();
        case RouteKind::LongDistance:    return std::make_unique<LongDistanceRoute>();
        case RouteKind::ExpressCommuter: return std::make_unique<ExpressCommuterRoute>();
        case RouteKind::ZoneCommuter:    return std::make_unique<ZoneCommuterRoute>();
        case RouteKind::HighSpeed:       return std::make_unique<HighSpeedRoute>();
        case RouteKind::Night:           return std::make_unique<NightRoute>();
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

std::unique_ptr<Route> readRoute(RouteKind kind) {
    switch (kind) {
        case RouteKind::Commuter:        return readAs<Route, CommuterRoute>();
        case RouteKind::LongDistance:    return readAs<Route, LongDistanceRoute>();
        case RouteKind::ExpressCommuter: return readAs<Route, ExpressCommuterRoute>();
        case RouteKind::ZoneCommuter:    return readAs<Route, ZoneCommuterRoute>();
        case RouteKind::HighSpeed:       return readAs<Route, HighSpeedRoute>();
        case RouteKind::Night:           return readAs<Route, NightRoute>();
    }
    return nullptr;
}

// ====================== Вывод ======================

void printRoute(std::ostream& os, const Route& r) {
    switch (r.kind()) {
        case RouteKind::Commuter:        os << static_cast<const CommuterRoute&>(r); break;
        case RouteKind::LongDistance:    os << static_cast<const LongDistanceRoute&>(r); break;
        case RouteKind::ExpressCommuter: os << static_cast<const ExpressCommuterRoute&>(r); break;
        case RouteKind::ZoneCommuter:    os << static_cast<const ZoneCommuterRoute&>(r); break;
        case RouteKind::HighSpeed:       os << static_cast<const HighSpeedRoute&>(r); break;
        case RouteKind::Night:           os << static_cast<const NightRoute&>(r); break;
    }
}

const char* routeKindName(RouteKind kind) {
    switch (kind) {
        case RouteKind::Commuter:        return "пригородный";
        case RouteKind::LongDistance:    return "дальний";
        case RouteKind::ExpressCommuter: return "экспресс";
        case RouteKind::ZoneCommuter:    return "зональный";
        case RouteKind::HighSpeed:       return "скоростной";
        case RouteKind::Night:           return "ночной";
    }
    return "-";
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

void printStations(const StationList& stations) {
    printByKind(stations, "Список станций пуст.",
                [](std::ostream& os, const Station& s) {
                    if (s.kind() == StationKind::Halt) os << static_cast<const HaltStation&>(s);
                    else os << static_cast<const TerminalStation&>(s);
                });
}

void printUsers(const PersonList& users) {
    printByKind(users, "Пользователей нет.", printUser);
}

void printRoutes(const RouteList& routes) {
    if (routes.empty()) {
        std::cout << "Расписание пусто.\n";
        return;
    }
    for (int k = 1; k <= 6; ++k) {
        bool header = false;
        for (const auto& r : routes) {
            if (static_cast<int>(r->kind()) != k) continue;
            if (!header) {
                std::cout << "Рейсы, тип «" << routeKindName(r->kind()) << "»:\n";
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
    core::io::printCell(std::cout, "Тип", 12);
    core::io::printCell(std::cout, "Поезд", 18);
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
        core::io::printCell(std::cout, routeKindName(r.kind()), 12);
        core::io::printCell(std::cout, r.getTrainName(), 18);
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

// Полная цепочка станций рейса; [x] - остановка, (x) - проезд без остановки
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

// ====================== Журнал действий (отмена) ======================

app::ActionLog journal(10);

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

// После отката указатели рейсов на станции восстанавливаются по ID
void rebindRoutes(Data& d) {
    for (auto& r : d.routes) {
        std::vector<Station*> list;
        for (int id : r->getPendingStationIds()) {
            if (Station* s = findById(d.stations, id)) list.push_back(s);
        }
        if (list.size() == r->getPendingStationIds().size()) r->bindStations(list);
    }
}

template <typename List, typename Factory>
void revert(List& list, const app::LogRecord& record, Factory make) {
    auto it = findIterator(list, record.id);
    switch (record.operation) {
        case app::Operation::Add:
            if (it != list.end()) list.erase(it);
            break;
        case app::Operation::Remove: {
            auto item = make(record.tag);
            restoreFrom(*item, record.snapshot);
            list.push_back(std::move(item));
            break;
        }
        case app::Operation::Edit:
            if (it != list.end()) restoreFrom(**it, record.snapshot);
            break;
    }
}

void undoLast(Data& d) {
    if (journal.empty()) {
        std::cout << "Нет действий для отмены.\n";
        return;
    }
    const app::LogRecord record = journal.pop();
    switch (record.entity) {
        case app::Entity::Station: revert(d.stations, record, makeStation); break;
        case app::Entity::Route:   revert(d.routes, record, makeRoute); break;
    }
    rebindRoutes(d);
    std::cout << "Последнее действие отменено.\n";
}

void printJournal() {
    if (journal.empty()) {
        std::cout << "Журнал пуст.\n";
        return;
    }
    static const char* operations[] = {"", "Добавление", "Удаление", "Изменение"};
    static const char* entities[] = {"", "Станция", "Рейс"};
    std::cout << "Записей: " << journal.size() << " из " << journal.capacity() << '\n' << '|';
    core::io::printCell(std::cout, "№", 4);
    core::io::printCell(std::cout, "Действие", 12);
    core::io::printCell(std::cout, "Объект", 10);
    core::io::printCell(std::cout, "ID", 6);
    std::cout << '\n';
    int number = 0;
    journal.forEach([&number](const app::LogRecord& r) {
        std::cout << '|';
        core::io::printCell(std::cout, std::to_string(++number), 4);
        core::io::printCell(std::cout, operations[static_cast<int>(r.operation)], 12);
        core::io::printCell(std::cout, entities[static_cast<int>(r.entity)], 10);
        core::io::printCell(std::cout, std::to_string(r.id), 6);
        std::cout << '\n';
    });
}

// ====================== Администратор: станции ======================

std::unique_ptr<Station> readStation(int type) {
    if (static_cast<StationKind>(type) == StationKind::Halt) return readAs<Station, HaltStation>();
    return readAs<Station, TerminalStation>();
}

void addStation(Data& d) {
    const int type = core::io::inputInt(std::cin, "Тип (1 - вокзал, все рейсы; 2 - станция, только зональные): ",
                                        "menu::stationType", 1, 2);
    auto station = readStation(type);
    if (findById(d.stations, station->getId()) ||
        findStationByName(d.stations, station->getName())) {
        throw core::ValidationException("Станция с таким ID или названием уже существует",
                                        core::ErrorCode::ValueOutOfRange, "Station::id");
    }
    const int id = station->getId();
    d.stations.push_back(std::move(station));
    journal.push({app::Operation::Add, app::Entity::Station, id, 0, ""});
    std::cout << "Станция добавлена.\n";
}

void editStation(Data& d) {
    Station* station = findById(d.stations, askId("ID станции для изменения: ", "Station::id"));
    if (!station) {
        std::cout << "Станция не найдена.\n";
        return;
    }
    const std::string before = dump(*station);
    station->edit();
    if (dump(*station) != before) {
        journal.push({app::Operation::Edit, app::Entity::Station, station->getId(), 0, before});
    }
    Station* sameName = findStationByName(d.stations, station->getName());
    if (sameName && sameName != station) {
        std::cout << "Внимание: такое же название уже есть у станции ID " << sameName->getId() << ".\n";
    }
    std::cout << "Готово.\n";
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
    journal.push({app::Operation::Remove, app::Entity::Station, id,
                  static_cast<int>((*it)->kind()), dump(**it)});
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
    if (d.stations.size() < 2) {
        std::cout << "Для рейса нужны хотя бы две станции.\n";
        return;
    }
    printStations(d.stations);

    std::cout << "Типы рейсов:\n1. Пригородный\n2. Дальнего следования\n"
                 "3. Пригородный экспресс\n4. Пригородный зональный\n"
                 "5. Скоростной\n6. Ночной\n";
    // Номера в меню совпадают со значениями RouteKind
    auto route = readRoute(static_cast<RouteKind>(
        core::io::inputInt(std::cin, "Тип рейса: ", "menu::routeType", 1, 6)));

    if (findById(d.routes, route->getId())) {
        throw core::ValidationException("Рейс с таким ID уже существует",
                                        core::ErrorCode::ValueOutOfRange, "Route::id");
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
    route->bindStations(list);
    printRouteStations(*route);
    const int id = route->getId();
    d.routes.push_back(std::move(route));
    journal.push({app::Operation::Add, app::Entity::Route, id, 0, ""});
    std::cout << "Рейс добавлен в расписание.\n";
}

void editRoute(Data& d) {
    Route* route = askRoute(d);
    if (!route) return;
    const std::string before = dump(*route);
    route->edit([&d](int id) { return findById(d.stations, id); });
    if (dump(*route) != before) {
        journal.push({app::Operation::Edit, app::Entity::Route, route->getId(), 0, before});
    }
    std::cout << "Готово.\n";
}

void removeRoute(Data& d) {
    const int id = askId("ID рейса для удаления: ", "Route::id");
    auto it = findIterator(d.routes, id);
    if (it == d.routes.end()) {
        std::cout << "Рейс не найден.\n";
        return;
    }
    journal.push({app::Operation::Remove, app::Entity::Route, id,
                  static_cast<int>((*it)->kind()), dump(**it)});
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

void editUser(Data& d) {
    Person* user = findById(d.users, askId("ID пользователя для изменения: ", "Person::id"));
    if (!user) {
        std::cout << "Пользователь не найден.\n";
        return;
    }
    user->edit([&d](const std::string& login) { return findUserByLogin(d.users, login) != nullptr; });
    std::cout << "Готово.\n";
}

void usersMenu(Data& d, const Person& self) {
    while (true) {
        std::cout << "\n--- Пользователи ---\n1. Показать\n2. Добавить администратора\n"
                     "3. Добавить клиента\n4. Удалить\n5. Пополнить баланс клиента\n"
                     "6. Изменить пользователя\n0. Назад\n";
        try {
            switch (menuChoice("menu::users", 6)) {
                case 1: printUsers(d.users); break;
                case 2: d.users.push_back(readUser(d, PersonRole::Admin)); std::cout << "Добавлен.\n"; break;
                case 3: d.users.push_back(readUser(d, PersonRole::Client)); std::cout << "Добавлен.\n"; break;
                case 4: removeUser(d, self); break;
                case 5: topUpClient(d); break;
                case 6: editUser(d); break;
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

void browseMenu(const Data& d) {
    while (true) {
        std::cout << "\n--- Просмотр и поиск ---\n"
                     "1. Все рейсы (по видам)\n2. Расписание по дате и времени\n"
                     "3. Рейсы по возрастанию цены\n4. Рейсы по числу свободных мест\n"
                     "5. Подробно о рейсе\n6. Прямые рейсы между станциями\n"
                     "7. Рейсы через станцию\n8. Рейсы на дату\n"
                     "9. Станции\n0. Назад\n";
        try {
            switch (core::io::inputInt(std::cin, "Выбор: ", "menu::browse", 0, 9)) {
                case 1: printRoutes(d.routes); break;
                case 2: printSorted(d, 1); break;
                case 3: printSorted(d, 2); break;
                case 4: printSorted(d, 3); break;
                case 5: showRouteDetails(d); break;
                case 6: findDirectRoutes(d); break;
                case 7: findRoutesThroughStation(d); break;
                case 8: findRoutesByDate(d); break;
                case 9: printStations(d.stations); break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}

// ====================== Статистика (админ) ======================

void printStatistics(const Data& d) {
    std::cout << "Станций: " << d.stations.size()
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
    std::cout << "Рейсов по типам:";
    for (int k = 1; k <= 6; ++k) {
        const auto count = std::count_if(d.routes.begin(), d.routes.end(),
            [k](const auto& r) { return static_cast<int>(r->kind()) == k; });
        std::cout << (k == 1 ? " " : ", ") << routeKindName(static_cast<RouteKind>(k)) << " " << count;
    }
    std::cout << '\n'
              << "Цена рейса: средняя " << core::io::formatDouble(sum / d.routes.size(), 2)
              << ", минимальная " << core::io::formatDouble((*minIt)->getTicketPrice(), 2)
              << ", максимальная " << core::io::formatDouble((*maxIt)->getTicketPrice(), 2) << '\n'
              << "Места (там, где ведётся учёт): занято " << total - freeSeats << " из " << total << '\n';
}

// ====================== Граф и алгоритмы ======================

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
    journal.clear();  // откат правки рейса вернул бы старое число свободных мест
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
    store.saveStationsText(d.stations);
    store.saveRoutesText(d.routes);
    store.savePersonsText(d.users);
    std::cout << "Данные сохранены в папку data/.\n";
}

void loadAll(Data& d, const ScheduleStorage& store) {
    Data fresh;
    fresh.stations = store.loadStationsText(makeStation);
    fresh.routes = store.loadRoutesText(fresh.stations);
    fresh.users = store.loadPersonsText(makePerson);
    d = std::move(fresh);
    journal.clear();  // старые записи относятся к прежним данным
    std::cout << "Загружено: станций " << d.stations.size()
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
                     "1. Станции\n2. Рейсы\n3. Пользователи\n"
                     "4. Просмотр и поиск\n5. Поиск пути (алгоритмы графа)\n6. Статистика\n"
                     "7. Сохранить данные\n8. Загрузить данные\n"
                     "9. Отменить последнее действие\n10. Журнал действий\n0. Выйти из аккаунта\n";
        try {
            switch (menuChoice("menu::admin", 10)) {
                case 1: stationsMenu(d); break;
                case 2: routesMenu(d); break;
                case 3: usersMenu(d, self); break;
                case 4: browseMenu(d); break;
                case 5: graphMenu(d); break;
                case 6: printStatistics(d); break;
                case 7: saveAll(d, store); break;
                case 8:
                    loadAll(d, store);
                    ensureDefaultAdmin(d);
                    std::cout << "Данные заменены, войдите заново.\n";
                    return true;
                case 9: undoLast(d); break;
                case 10: printJournal(); break;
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
    const ScheduleStorage store("data", makeRoute);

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