// src/ui/Console.cpp
#include "ui/Console.hpp"

#include <string>

#include "core/containers/CircularListAlgorithms.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"
#include "domain/routes/CommuterRoute.hpp"
#include "domain/routes/ExpressCommuterRoute.hpp"
#include "domain/routes/HighSpeedRoute.hpp"
#include "domain/routes/LongDistanceRoute.hpp"
#include "domain/routes/NightRoute.hpp"
#include "domain/routes/ZoneCommuterRoute.hpp"
#include "domain/users/Admin.hpp"
#include "domain/users/Client.hpp"

namespace ui {

using namespace domain;

namespace {

// Ввод по конкретному типу: оператор >> выбирается по статическому типу
template <typename Base, typename T>
std::unique_ptr<Base> readAs() {
    auto item = std::make_unique<T>();
    std::cin >> *item;
    return item;
}

} // namespace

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
void printRouteTable(const app::RouteView& view, const std::function<double(const Route&)>& price) {
    if (view.empty()) {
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
    for (const Route* row : view) {
        const Route& r = *row;
        std::cout << '|';
        core::io::printCell(std::cout, std::to_string(r.getId()), 5);
        core::io::printCell(std::cout, routeKindName(r.kind()), 12);
        core::io::printCell(std::cout, r.getTrainName(), 18);
        core::io::printCell(std::cout, r.getOrigin(), 16);
        core::io::printCell(std::cout, r.getDestination(), 16);
        core::io::printCell(std::cout, r.getDepartureDate(), 11);
        core::io::printCell(std::cout, r.getDepartureTime(), 6);
        core::io::printCell(std::cout, core::io::formatDouble(price(r), 2), 9);
        core::io::printCell(std::cout,
                            r.isSeatAccounting()
                                ? std::to_string(r.getFreeSeats()) + "/" + std::to_string(r.getTotalSeats())
                                : std::string("-"), 9);
        std::cout << '\n';
    }
}
void printRoutePath(const Route& r) {
    std::cout << "Рейс " << r.getId() << ": ";
    bool first = true;
    for (const std::string& name : r.getStationNames()) {
        std::cout << (first ? "" : " -> ") << name;
        first = false;
    }
    std::cout << '\n';
}

std::unique_ptr<Person> readPerson(const app::ScheduleManager& manager, PersonRole role) {
    const std::string name = core::io::inputLine(std::cin, "Имя: ", "Person::name");
    const std::string login = core::io::inputLine(std::cin, "Логин: ", "Person::login");
    const std::string password = core::io::inputLine(std::cin, "Пароль: ", "Person::password");
    const int id = manager.nextPersonId();
    if (role == PersonRole::Admin) return std::make_unique<Admin>(id, name, login, password);

    const double balance = core::io::inputDouble(std::cin, "Начальный баланс: ", "Client::balance", 0.0);
    return std::make_unique<Client>(id, name, login, password, balance);
}

void printUsers(const PersonRing& users) {
    printByKind(users, "Пользователей нет.", [](std::ostream& os, const Person& p) {
        if (p.role() == PersonRole::Client) os << static_cast<const Client&>(p);
        else os << p;
    });
}

void printRoutes(const RouteRing& routes) {
    if (routes.empty()) {
        std::cout << "Расписание пусто.\n";
        return;
    }
    for (const RouteKind kind : kAllRouteKinds) {
        app::RouteView ofKind;
        for (const auto& r : routes) {
            if (r->kind() != kind) continue;
            const Route* ptr = r.get();
            ofKind.insert(ptr);
        }
        if (ofKind.empty()) continue;
        core::CircularListAlgorithms::sort(ofKind, [](const Route* a, const Route* b) {
            return a->getId() < b->getId();
        });
        std::cout << "Рейсы, тип «" << routeKindName(kind) << "»:\n";
        ofKind.peek()->printTableHeader(std::cout);
        std::cout << '\n';
        for (const Route* r : ofKind) {
            printRoute(std::cout, *r);
            std::cout << '\n';
        }
    }
}

void printJournal(app::ActionLog& journal) {
    if (journal.empty()) {
        std::cout << "Журнал пуст.\n";
        return;
    }
    static const char* operations[] = {"", "Добавление", "Удаление", "Изменение"};
    std::cout << "Записей: " << journal.size() << " из " << journal.capacity() << '\n' << '|';
    core::io::printCell(std::cout, "№", 4);
    core::io::printCell(std::cout, "Действие", 12);
    core::io::printCell(std::cout, "ID рейса", 10);
    std::cout << '\n';
    int number = 0;
    journal.forEach([&number](const app::LogRecord& r) {
        std::cout << '|';
        core::io::printCell(std::cout, std::to_string(++number), 4);
        core::io::printCell(std::cout, operations[static_cast<int>(r.operation)], 12);
        core::io::printCell(std::cout, std::to_string(r.id), 10);
        std::cout << '\n';
    });
}

void printStatistics(const app::ScheduleManager& manager) {
    const auto& routes = manager.getRoutes();
    std::cout << "Рейсов: " << routes.size()
              << ", пользователей: " << manager.getPeople().size() << '\n';
    if (routes.empty()) return;

    double sum = 0.0;
    double minPrice = routes.peek()->getTicketPrice();
    double maxPrice = minPrice;
    int total = 0;
    int freeSeats = 0;
    for (const auto& r : routes) {
        sum += r->getTicketPrice();
        minPrice = std::min(minPrice, r->getTicketPrice());
        maxPrice = std::max(maxPrice, r->getTicketPrice());
        if (!r->isSeatAccounting()) continue;
        total += r->getTotalSeats();
        freeSeats += r->getFreeSeats();
    }
    std::cout << "Рейсов по типам:";
    for (const RouteKind kind : kAllRouteKinds) {
        const auto count = core::CircularListAlgorithms::countIf(routes,
            [kind](const auto& r) { return r->kind() == kind; });
        std::cout << (kind == RouteKind::Commuter ? " " : ", ") << routeKindName(kind) << " " << count;
    }
    std::cout << '\n'
              << "Цена рейса: средняя " << core::io::formatDouble(sum / routes.size(), 2)
              << ", минимальная " << core::io::formatDouble(minPrice, 2)
              << ", максимальная " << core::io::formatDouble(maxPrice, 2) << '\n'
              << "Места (там, где ведётся учёт): занято " << total - freeSeats << " из " << total << '\n';
}

} // namespace ui
