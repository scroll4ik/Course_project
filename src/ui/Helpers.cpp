// src/ui/Helpers.cpp
#include "ui/Helpers.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"
#include "domain/routes/CommuterRoute.hpp"
#include "domain/routes/ExpressCommuterRoute.hpp"
#include "domain/routes/HighSpeedRoute.hpp"
#include "domain/routes/LongDistanceRoute.hpp"
#include "domain/routes/NightRoute.hpp"
#include "domain/routes/ZoneCommuterRoute.hpp"
#include "domain/stations/HaltStation.hpp"
#include "domain/stations/TerminalStation.hpp"
#include "domain/users/Admin.hpp"
#include "domain/users/Client.hpp"

namespace ui {

using namespace domain;
using app::Data;
using app::findById;

int askId(const char* prompt, const char* context) {
    return core::io::inputInt(std::cin, prompt, context, 1);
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

void printUser(std::ostream& os, const Person& p) {
    if (p.role() == PersonRole::Client) os << static_cast<const Client&>(p);
    else os << p;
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

std::unique_ptr<Station> readStation(int type) {
    if (static_cast<StationKind>(type) == StationKind::Halt) return readAs<Station, HaltStation>();
    return readAs<Station, TerminalStation>();
}

std::unique_ptr<Person> readUser(const Data& d, PersonRole role) {
    const std::string name = core::io::inputLine(std::cin, "Имя: ", "Person::name");
    const std::string login = core::io::inputLine(std::cin, "Логин: ", "Person::login");
    const std::string password = core::io::inputLine(std::cin, "Пароль: ", "Person::password");
    if (findUserByLogin(d.users, login)) {
        throw core::ValidationException("Пользователь с таким логином уже существует",
                                        core::ErrorCode::ValueOutOfRange, "Person::login");
    }
    const int id = app::nextUserId(d.users);
    if (role == PersonRole::Admin) return std::make_unique<Admin>(id, name, login, password);

    const double balance = core::io::inputDouble(std::cin, "Начальный баланс: ", "Client::balance", 0.0);
    return std::make_unique<Client>(id, name, login, password, balance);
}

void registerClient(Data& d) {
    d.users.push_back(readUser(d, PersonRole::Client));
    std::cout << "Регистрация завершена, войдите как клиент.\n";
}

} // namespace ui
