// src/ui/Menu.cpp
#include "ui/Menu.hpp"

#include <ctime>
#include <exception>

#include "core/io/Format.hpp"
#include "ui/Console.hpp"

namespace ui {

using namespace domain;

namespace {

int choose(int maxValue) {
    return core::io::inputInt(std::cin, "Выбор: ", "menu::choice", 0, maxValue);
}

void printError(const std::exception& ex) {
    std::cout << "Ошибка: " << ex.what() << '\n';
}

// Текущие дата и время в формате рейсов: ГГГГ-ММ-ДД и ЧЧ:ММ
void currentDateTime(std::string& date, std::string& time) {
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    char buffer[16];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", local);
    date = buffer;
    std::strftime(buffer, sizeof(buffer), "%H:%M", local);
    time = buffer;
}

} // namespace

// ====================== Администратор ======================

template <typename Role>
void Menu<Role>::runAdmin(Admin& admin) {
    while (true) {
        std::cout << "\n--- Администратор: " << admin.getName() << " ---\n"
                     "1. Рейсы\n2. Пользователи\n3. Просмотр и поиск\n4. Статистика\n"
                     "5. Сохранить данные\n6. Загрузить данные\n"
                     "7. Отменить последнее действие\n8. Журнал действий\n0. Выйти из аккаунта\n";
        try {
            switch (choose(8)) {
                case 1: routesMenu(); break;
                case 2: usersMenu(admin); break;
                case 3: browseMenu(); break;
                case 4: printStatistics(manager); break;
                case 5: manager.saveAll(); std::cout << "Данные сохранены в папку data/.\n"; break;
                case 6:
                    manager.reloadAll();
                    manager.ensureDefaultAdmin();
                    std::cout << "Данные заменены, войдите заново.\n";
                    return;  // объект admin мог исчезнуть вместе со старыми данными
                case 7:
                    std::cout << (manager.undoLast() ? "Последнее действие отменено.\n"
                                                     : "Нет действий для отмены.\n");
                    break;
                case 8: printJournal(manager.getJournal()); break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            printError(ex);
        }
    }
}

template <typename Role>
void Menu<Role>::routesMenu() {
    while (true) {
        std::cout << "\n--- Рейсы ---\n1. Показать\n2. Добавить\n3. Изменить\n4. Удалить\n0. Назад\n";
        try {
            switch (choose(4)) {
                case 1: printRoutes(manager.getRoutes()); break;
                case 2: addRoute(); break;
                case 3: editRoute(); break;
                case 4:
                    manager.removeRoute(askId("ID рейса для удаления: ", "Route::id"));
                    std::cout << "Рейс удалён.\n";
                    break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            printError(ex);
        }
    }
}

template <typename Role>
void Menu<Role>::addRoute() {
    std::cout << "Типы рейсов:\n1. Пригородный\n2. Дальнего следования\n"
                 "3. Пригородный экспресс\n4. Пригородный зональный\n"
                 "5. Скоростной\n6. Ночной\n";
    // Номера в меню совпадают со значениями RouteKind
    auto route = readRoute(static_cast<RouteKind>(
        core::io::inputInt(std::cin, "Тип рейса: ", "menu::routeType", 1, 6)));
    const int id = route->getId();
    manager.addRoute(std::move(route));
    printRoutePath(*manager.findRoute(id));
    std::cout << "Рейс добавлен в расписание.\n";
}

template <typename Role>
void Menu<Role>::editRoute() {
    Route* route = manager.findRoute(askId("ID рейса: ", "Route::id"));
    if (!route) {
        std::cout << "Рейс не найден.\n";
        return;
    }
    const std::string before = app::snapshotOf(*route);
    route->edit();
    if (app::snapshotOf(*route) != before) manager.recordEdit(route->getId(), before);
    std::cout << "Готово.\n";
}

template <typename Role>
void Menu<Role>::usersMenu(const Admin& admin) {
    while (true) {
        std::cout << "\n--- Пользователи ---\n1. Показать\n2. Добавить администратора\n"
                     "3. Добавить клиента\n4. Удалить\n5. Пополнить баланс клиента\n"
                     "6. Изменить пользователя\n0. Назад\n";
        try {
            switch (choose(6)) {
                case 1: printUsers(manager.getPeople()); break;
                case 2: manager.addPerson(readPerson(manager, PersonRole::Admin)); std::cout << "Добавлен.\n"; break;
                case 3: manager.addPerson(readPerson(manager, PersonRole::Client)); std::cout << "Добавлен.\n"; break;
                case 4:
                    manager.removePerson(askId("ID пользователя для удаления: ", "Person::id"), admin.getId());
                    std::cout << "Пользователь удалён.\n";
                    break;
                case 5: topUpClient(); break;
                case 6: editUser(); break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            printError(ex);
        }
    }
}

template <typename Role>
void Menu<Role>::topUpClient() {
    auto* client = dynamic_cast<Client*>(manager.findPerson(askId("ID клиента: ", "Person::id")));
    if (!client) {
        std::cout << "Клиент не найден.\n";
        return;
    }
    const double amount = core::io::inputDouble(std::cin, "Сумма пополнения: ", "Client::balance", 0.0);
    client->setBalance(client->getBalance() + amount);
    std::cout << "Баланс: " << core::io::formatDouble(client->getBalance(), 2) << '\n';
}

template <typename Role>
void Menu<Role>::editUser() {
    Person* user = manager.findPerson(askId("ID пользователя для изменения: ", "Person::id"));
    if (!user) {
        std::cout << "Пользователь не найден.\n";
        return;
    }
    user->edit([this](const std::string& login) { return manager.loginTaken(login); });
    std::cout << "Готово.\n";
}

// ====================== Клиент ======================

template <typename Role>
void Menu<Role>::runClient(Client& client) {
    while (true) {
        std::cout << "\n--- Клиент: " << client.getName() << " ---\n"
                     "1. Просмотр и поиск рейсов\n2. Купить билет\n3. Баланс\n0. Выйти из аккаунта\n";
        try {
            switch (choose(3)) {
                case 1: browseMenu(); break;
                case 2: buyTicket(client); break;
                case 3: showBalance(client); break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            printError(ex);
        }
    }
}

template <typename Role>
void Menu<Role>::buyTicket(Client& client) {
    app::RouteFilter filter;
    filter.from = core::io::inputLine(std::cin, "Откуда: ", "Route::stationName");
    filter.to = core::io::inputLine(std::cin, "Куда: ", "Route::stationName");
    const app::RouteView found = manager.findRoutes(filter, app::SortMode::ByDeparture);
    if (found.empty()) {
        std::cout << "Прямых рейсов между этими станциями нет.\n";
        return;
    }
    std::cout << "Прямые рейсы (цена за участок):\n";
    printRouteTable(found, [&](const Route& r) { return manager.priceFor(r, filter.from, filter.to); });

    const int routeId = askId("ID рейса: ", "Route::id");
    const int count = core::io::inputInt(std::cin, "Количество билетов: ", "Route::bookSeats", 1);
    if (!core::io::inputBool(std::cin, "Подтвердить покупку (1 - да, 0 - нет): ", "menu::confirm")) {
        std::cout << "Покупка отменена.\n";
        return;
    }
    const double total = manager.buyTicket(client, routeId, filter.from, filter.to, count);
    std::cout << "Куплено билетов: " << count << " на сумму " << core::io::formatDouble(total, 2)
              << ". Остаток на балансе: " << core::io::formatDouble(client.getBalance(), 2) << '\n';
}

template <typename Role>
void Menu<Role>::showBalance(Client& client) {
    std::cout << "Баланс: " << core::io::formatDouble(client.getBalance(), 2) << '\n';
    if (!core::io::inputBool(std::cin, "Пополнить (1 - да, 0 - нет): ", "menu::topUp")) return;
    const double amount = core::io::inputDouble(std::cin, "Сумма пополнения: ", "Client::balance", 0.0);
    client.setBalance(client.getBalance() + amount);
    std::cout << "Баланс: " << core::io::formatDouble(client.getBalance(), 2) << '\n';
}

// ====================== Общие пункты ======================

template <typename Role>
void Menu<Role>::browseMenu() {
    while (true) {
        std::cout << "\n--- Просмотр и поиск ---\n"
                     "1. Все рейсы (по видам)\n2. Поиск по параметрам\n3. Ближайшие рейсы\n"
                     "4. Подробно о рейсе\n0. Назад\n";
        try {
            switch (choose(4)) {
                case 1: printRoutes(manager.getRoutes()); break;
                case 2: searchRoutes(); break;
                case 3: showUpcoming(); break;
                case 4: showRouteDetails(); break;
                case 0: return;
            }
        } catch (const std::exception& ex) {
            printError(ex);
        }
    }
}

// Пользователь задаёт только нужные параметры, остальные пропускает
template <typename Role>
void Menu<Role>::searchRoutes() {
    app::RouteFilter filter;
    auto ask = [](const char* question) {
        return core::io::inputBool(std::cin, question, "menu::filter");
    };
    if (ask("Задать станцию отправления (1 - да, 0 - нет): ")) {
        filter.from = core::io::inputLine(std::cin, "Откуда: ", "Route::stationName");
    }
    if (ask("Задать станцию прибытия (1 - да, 0 - нет): ")) {
        filter.to = core::io::inputLine(std::cin, "Куда: ", "Route::stationName");
    }
    if (ask("Задать дату (1 - да, 0 - нет): ")) {
        filter.date = core::io::inputLine(std::cin, "Дата (ГГГГ-ММ-ДД): ", "Route::departureDate");
    }
    if (ask("Задать время, не раньше (1 - да, 0 - нет): ")) {
        filter.timeFrom = core::io::inputLine(std::cin, "Не раньше (ЧЧ:ММ): ", "Route::departureTime");
    }
    if (ask("Только со свободными местами (1 - да, 0 - нет): ")) {
        filter.minFreeSeats = core::io::inputInt(std::cin, "Сколько мест нужно: ", "menu::minSeats", 1);
    }
    if (ask("Ограничить цену (1 - да, 0 - нет): ")) {
        filter.maxPrice = core::io::inputDouble(std::cin, "Максимальная цена: ", "menu::maxPrice", 0.0);
    }
    if (ask("Задать тип рейса (1 - да, 0 - нет): ")) {
        filter.kind = core::io::inputInt(std::cin,
            "Тип (1 - пригородный, 2 - дальний, 3 - экспресс, 4 - зональный, 5 - скоростной, 6 - ночной): ",
            "menu::kind", 1, 6);
    }
    const int order = core::io::inputInt(std::cin,
        "Сортировка (1 - по отправлению, 2 - по цене, 3 - по свободным местам): ", "menu::order", 1, 3);

    const app::RouteView found = manager.findRoutes(filter, static_cast<app::SortMode>(order));
    printRouteTable(found, [&](const Route& r) {
        return manager.priceFor(r, filter.from, filter.to);
    });
    std::cout << "Найдено рейсов: " << found.size() << '\n';
}

template <typename Role>
void Menu<Role>::showUpcoming() {
    std::string date;
    std::string time;
    currentDateTime(date, time);
    std::cout << "Сейчас: " << date << ' ' << time << '\n';
    const app::RouteView found = manager.upcomingRoutes(date, time, 5);
    printRouteTable(found, [this](const Route& r) { return manager.priceFor(r, "", ""); });
}

template <typename Role>
void Menu<Role>::showRouteDetails() {
    const Route* r = manager.findRoute(askId("ID рейса: ", "Route::id"));
    if (!r) {
        std::cout << "Рейс не найден.\n";
        return;
    }
    r->printTableHeader(std::cout);
    std::cout << '\n';
    printRoute(std::cout, *r);
    std::cout << '\n';
    printRoutePath(*r);
}

template class Menu<Admin>;
template class Menu<Client>;

} // namespace ui
