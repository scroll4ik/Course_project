// src/ui/AdminActions.cpp
#include <algorithm>
#include <iostream>
#include <numeric>
#include <utility>

#include "app/Undo.hpp"
#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"
#include "ui/Browse.hpp"
#include "ui/Helpers.hpp"
#include "ui/RoleActions.hpp"
#include "ui/Routing.hpp"

namespace ui {

using namespace domain;
using app::Data;
using app::dump;
using app::findById;
using app::findIterator;

namespace {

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
    d.journal.push({app::Operation::Add, app::Entity::Station, id, 0, ""});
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
        d.journal.push({app::Operation::Edit, app::Entity::Station, station->getId(), 0, before});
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
    d.journal.push({app::Operation::Remove, app::Entity::Station, id,
                  static_cast<int>((*it)->kind()), dump(**it)});
    d.stations.erase(it);
    std::cout << "Станция удалена.\n";
}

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
    d.journal.push({app::Operation::Add, app::Entity::Route, id, 0, ""});
    std::cout << "Рейс добавлен в расписание.\n";
}

void editRoute(Data& d) {
    Route* route = askRoute(d);
    if (!route) return;
    const std::string before = dump(*route);
    route->edit([&d](int id) { return findById(d.stations, id); });
    if (dump(*route) != before) {
        d.journal.push({app::Operation::Edit, app::Entity::Route, route->getId(), 0, before});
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
    d.journal.push({app::Operation::Remove, app::Entity::Route, id,
                  static_cast<int>((*it)->kind()), dump(**it)});
    d.routes.erase(it);
    std::cout << "Рейс удалён.\n";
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

void saveAll(const Data& d, const storage::ScheduleStorage& store) {
    store.savePersonsText(d.users);
    store.saveStationsText(d.stations);
    for (const RouteKind kind : kAllRouteKinds) store.saveRoutesText(kind, d.routes);
    std::cout << "Данные сохранены в папку data/.\n";
}

// Данные заменяются целиком, поэтому после этого сессия администратора завершается
void reloadAll(Data& d, const storage::ScheduleStorage& store) {
    Data fresh;
    fresh.users = store.loadPersonsText();
    fresh.stations = store.loadStationsText();
    for (const RouteKind kind : kAllRouteKinds) store.loadRoutesText(kind, fresh.stations, fresh.routes);
    d = std::move(fresh);
    app::ensureDefaultAdmin(d);
    std::cout << "Загружено: станций " << d.stations.size() << ", рейсов " << d.routes.size()
              << ", пользователей " << d.users.size() << ".\nДанные заменены, войдите заново.\n";
}

void stationsMenu(Data& d) {
    runMenu("Станции", {
        {"Показать", [&d] { printStations(d.stations); }},
        {"Добавить", [&d] { addStation(d); }},
        {"Изменить", [&d] { editStation(d); }},
        {"Удалить",  [&d] { removeStation(d); }},
    });
}

void routesMenu(Data& d) {
    runMenu("Рейсы", {
        {"Показать", [&d] { printRoutes(d.routes); }},
        {"Добавить", [&d] { addRoute(d); }},
        {"Изменить", [&d] { editRoute(d); }},
        {"Удалить",  [&d] { removeRoute(d); }},
    });
}

void usersMenu(Data& d, const Person& self) {
    runMenu("Пользователи", {
        {"Показать",                  [&d] { printUsers(d.users); }},
        {"Добавить администратора",   [&d] { d.users.push_back(readUser(d, PersonRole::Admin));
                                             std::cout << "Добавлен.\n"; }},
        {"Добавить клиента",          [&d] { d.users.push_back(readUser(d, PersonRole::Client));
                                             std::cout << "Добавлен.\n"; }},
        {"Удалить",                   [&d, &self] { removeUser(d, self); }},
        {"Пополнить баланс клиента",  [&d] { topUpClient(d); }},
        {"Изменить пользователя",     [&d] { editUser(d); }},
    });
}

} // namespace

std::vector<MenuItem> RoleActions<Admin>::items(Data& d, Admin& admin,
                                                const storage::ScheduleStorage& store) {
    return {
        {"Станции",                     [&d] { stationsMenu(d); }},
        {"Рейсы",                       [&d] { routesMenu(d); }},
        {"Пользователи",                [&d, &admin] { usersMenu(d, admin); }},
        {"Просмотр и поиск",            [&d] { browseMenu(d); }},
        {"Поиск пути (алгоритмы графа)",[&d] { graphMenu(d); }},
        {"Статистика",                  [&d] { printStatistics(d); }},
        {"Сохранить данные",            [&d, &store] { saveAll(d, store); }},
        {"Загрузить данные",            [&d, &store] { reloadAll(d, store); }, true},
        {"Отменить последнее действие", [&d] { app::undoLast(d); }},
        {"Журнал действий",             [&d] { app::printJournal(d); }},
    };
}

} // namespace ui
