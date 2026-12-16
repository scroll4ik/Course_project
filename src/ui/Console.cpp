// src/ui/Console.cpp
#include "ui/Console.hpp"

#include <variant>

#include "core/containers/CircularListAlgorithms.hpp"
#include "core/io/SafeInput.hpp"
#include "core/time/SimulationClock.hpp"
#include "domain/routes/CommuterRoute.hpp"
#include "domain/routes/ExpressCommuterRoute.hpp"
#include "domain/routes/HighSpeedRoute.hpp"
#include "domain/routes/LongDistanceRoute.hpp"
#include "domain/routes/NightRoute.hpp"
#include "domain/routes/ZoneCommuterRoute.hpp"
#include "domain/users/Admin.hpp"

namespace ui {

using namespace domain;
using core::io::Align;
using core::io::Money;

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

const char* routeKindName(RouteKind kind) {
    static const char* names[] = {"пригородный", "дальний", "экспресс", "зональный", "скоростной", "ночной"};
    return names[static_cast<int>(kind) - 1];
}

void printRouteTable(const app::ScheduleManager& manager, const app::RouteView& view,
                     const std::string& from, const std::string& to) {
    if (view.empty()) {
        printEmpty("Подходящих рейсов нет.");
        return;
    }
    std::cout << '|';
    core::io::printCell(std::cout, "ID", 5, Align::Right);
    core::io::printCell(std::cout, "Тип", 12);
    core::io::printCell(std::cout, "Поезд", 18);
    core::io::printCell(std::cout, "Откуда", 16);
    core::io::printCell(std::cout, "Куда", 16);
    core::io::printCell(std::cout, "Дата", 10);
    core::io::printCell(std::cout, "Время", 5);
    core::io::printCell(std::cout, "Цена, BYN", 9, Align::Right);
    core::io::printCell(std::cout, "Места", 9, Align::Right);
    std::cout << '\n';
    for (const Route* r : view) {
        std::cout << '|';
        core::io::printCell(std::cout, std::to_string(r->getId()), 5, Align::Right);
        core::io::printCell(std::cout, routeKindName(r->kind()), 12);
        core::io::printCell(std::cout, r->getTrainName(), 18);
        core::io::printCell(std::cout, r->getOrigin(), 16);
        core::io::printCell(std::cout, r->getDestination(), 16);
        core::io::printCell(std::cout, core::time::formatDate(r->getDeparture()), 10);
        core::io::printCell(std::cout, core::time::formatTime(r->getDeparture()), 5);
        // та же цена, что списывается при покупке
        core::io::printCell(std::cout, core::io::formatMoney(manager.priceFor(*r, from, to)), 9, Align::Right);
        const bool none = r->isSeatAccounting() && r->getFreeSeats() == 0;
        core::io::printCell(std::cout,
                            r->isSeatAccounting()
                                ? std::to_string(r->getFreeSeats()) + "/" + std::to_string(r->getTotalSeats())
                                : std::string("-"),
                            9, Align::Right, none ? core::io::Style::Warning : core::io::Style::Muted);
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

    const Money balance = core::io::toMoney(
        core::io::inputDouble(std::cin, "Начальный баланс, BYN: ", "Client::balance", 0.0));
    return std::make_unique<Client>(id, name, login, password, balance);
}

void printUsers(const PersonRing& users) { printByKind(users, "Пользователей нет."); }

void printRoutes(const app::ScheduleManager& manager) {
    const RouteRings& rings = manager.getRoutes();
    bool any = false;
    // Один блок: рейсы нужной активности, внутри - по видам и по возрастанию ID
    auto printPart = [&](bool active, const char* title, core::io::Style style) {
        bool header = false;
        for (const RouteKind kind : kAllRouteKinds) {
            std::vector<const Route*> part;
            for (const auto& r : rings[ringIndex(kind)]) {
                if (manager.isActive(*r) == active) part.push_back(r.get());
            }
            if (part.empty()) continue;
            if (!header) {
                std::cout << core::io::paint(title, style) << '\n';
                header = true;
                any = true;
            }
            std::sort(part.begin(), part.end(), [](const Route* a, const Route* b) { return a->getId() < b->getId(); });
            std::cout << "Тип «" << routeKindName(kind) << "»:\n";
            part.front()->printTableHeader(std::cout);
            std::cout << '\n';
            for (const Route* r : part) std::cout << *r << '\n';  // виртуальный вывод
        }
    };
    printPart(true, "== Актуальные рейсы ==", core::io::Style::Success);
    printPart(false, "== Ушедшие рейсы ==", core::io::Style::Muted);
    if (!any) printEmpty("Расписание пусто.");
}

void printTickets(const app::ScheduleManager& manager, const Client& client) {
    bool any = false;
    auto printPart = [&](bool active, const char* title, core::io::Style style) {
        bool header = false;
        for (const Ticket& t : client.tickets) {
            if (t.isActive(manager.now()) != active) continue;
            if (!header) {
                std::cout << core::io::paint(title, style) << "\n|";
                core::io::printCell(std::cout, "Билет", 6, Align::Right);
                core::io::printCell(std::cout, "Рейс", 5, Align::Right);
                core::io::printCell(std::cout, "Откуда", 16);
                core::io::printCell(std::cout, "Куда", 16);
                core::io::printCell(std::cout, "Мест", 4, Align::Right);
                core::io::printCell(std::cout, "Оплата, BYN", 11, Align::Right);
                core::io::printCell(std::cout, "Отправление", 16);
                std::cout << '\n';
                header = true;
                any = true;
            }
            std::cout << '|';
            core::io::printCell(std::cout, std::to_string(t.id), 6, Align::Right);
            core::io::printCell(std::cout, std::to_string(t.routeId), 5, Align::Right);
            core::io::printCell(std::cout, t.from, 16);
            core::io::printCell(std::cout, t.to, 16);
            core::io::printCell(std::cout, std::to_string(t.seats), 4, Align::Right);
            core::io::printCell(std::cout, core::io::formatMoney(t.paid), 11, Align::Right);
            core::io::printCell(std::cout, core::time::formatDate(t.validUntil) + " " + core::time::formatTime(t.validUntil), 16);
            std::cout << '\n';
        }
    };
    printPart(true, "== Актуальные билеты ==", core::io::Style::Success);
    printPart(false, "== Ушедшие билеты (возврат невозможен) ==", core::io::Style::Muted);
    if (!any) printEmpty("Билетов нет.");
}

void printJournal(const app::ActionLog& journal) {
    if (journal.empty()) {
        printEmpty("Журнал пуст.");
        return;
    }
    printWarning("История хранится только в текущем сеансе, не более " + std::to_string(journal.capacity()) + " записей.");
    std::cout << '|';
    core::io::printCell(std::cout, "№", 4, Align::Right);
    core::io::printCell(std::cout, "Действие", 22);
    core::io::printCell(std::cout, "Объект", 14);
    std::cout << '\n';
    int number = 0;
    journal.forEach([&number](const app::LogRecord& record) {
        static const char* operations[] = {"", "Добавление рейса", "Удаление рейса", "Изменение рейса"};
        std::string action, object;
        std::visit([&](const auto& r) {
            using T = std::decay_t<decltype(r)>;
            if constexpr (std::is_same_v<T, app::RouteRecord>) {
                action = operations[static_cast<int>(r.operation)];
                object = "рейс " + std::to_string(r.id);
            } else if constexpr (std::is_same_v<T, app::BuyTicketRecord>) {
                action = "Покупка билета";
                object = "билет " + std::to_string(r.ticketId);
            } else {
                action = "Перевод времени";
                object = core::time::formatDate(r.previous) + " " + core::time::formatTime(r.previous);
            }
        }, record);
        std::cout << '|';
        core::io::printCell(std::cout, std::to_string(++number), 4, Align::Right);
        core::io::printCell(std::cout, action, 22);
        core::io::printCell(std::cout, object, 14);
        std::cout << '\n';
    });
}

void printStatistics(const app::ScheduleManager& manager) {
    const auto& rings = manager.getRoutes();
    std::size_t count = 0;
    Money sum = 0, minPrice = 0, maxPrice = 0;
    int total = 0, freeSeats = 0;
    for (const auto& ring : rings) {
        for (const auto& r : ring) {
            const Money price = r->fullPrice();
            minPrice = count == 0 ? price : std::min(minPrice, price);
            maxPrice = count == 0 ? price : std::max(maxPrice, price);
            sum += price;
            ++count;
            if (!r->isSeatAccounting()) continue;
            total += r->getTotalSeats();
            freeSeats += r->getFreeSeats();
        }
    }
    std::cout << "Рейсов: " << count << ", пользователей: " << manager.getPeople().size() << '\n';
    if (count == 0) return;
    std::cout << "Рейсов по типам:";
    for (const RouteKind kind : kAllRouteKinds) {
        std::cout << (kind == RouteKind::Commuter ? " " : ", ") << routeKindName(kind) << " "
                  << rings[ringIndex(kind)].size();
    }
    std::cout << "\nЦена рейса, BYN: средняя " << core::io::formatMoney(sum / static_cast<Money>(count))
              << ", минимальная " << core::io::formatMoney(minPrice)
              << ", максимальная " << core::io::formatMoney(maxPrice) << '\n'
              << "Места (там, где ведётся учёт): занято " << total - freeSeats << " из " << total << '\n';
}

void printError(const std::string& text) {
    std::cout << core::io::paint("Ошибка:", core::io::Style::Error) << ' ' << text << '\n';
}

void printWarning(const std::string& text) {
    std::cout << core::io::paint("Предупреждение:", core::io::Style::Warning) << ' ' << text << '\n';
}

void printDone(const std::string& text) {
    std::cout << core::io::paint("Готово:", core::io::Style::Success) << ' ' << text << '\n';
}

void printEmpty(const std::string& text) {
    std::cout << core::io::paint(text, core::io::Style::Muted) << '\n';
}

void printHeading(const std::string& text) {
    std::cout << '\n' << core::io::paint("--- " + text + " ---", core::io::Style::Heading) << '\n';
}

void waitEnter() {
    if (!core::io::clearEnabled()) return;
    std::cout << core::io::paint("Нажмите Enter, чтобы продолжить...", core::io::Style::Muted);
    std::string line;
    std::getline(std::cin, line);
}

} // namespace ui
