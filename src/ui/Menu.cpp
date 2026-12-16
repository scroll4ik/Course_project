// src/ui/Menu.cpp
#include "ui/Menu.hpp"

#include "core/time/SimulationClock.hpp"

namespace ui {

using namespace domain;
using core::io::Money;

namespace {

// Контексты экранов: менеджер и, где нужно, вошедший пользователь
struct BrowseCtx { app::ScheduleManager& m; };
struct ClientCtx { app::ScheduleManager& m; Client& client; };
struct AdminCtx { app::ScheduleManager& m; Admin& admin; };

using Result = MenuResult;

Money askMoney(const char* prompt, const char* field) {
    return core::io::toMoney(core::io::inputDouble(std::cin, prompt, field, 0.0));
}

// ---------- Время ----------

void printNow(const app::ScheduleManager& m) { std::cout << "Модельное время: " << m.clockText() << '\n'; }

Result showUpcoming(BrowseCtx& c) {
    printNow(c.m);
    printRouteTable(c.m, c.m.upcomingRoutes(5), "", "");
    return Result::Continue;
}

Result advance(BrowseCtx& c, int minutes, int days) {
    c.m.advanceTime(minutes, days);
    printDone("время " + c.m.clockText());
    return Result::Continue;
}

Result setTime(BrowseCtx& c) {
    const std::string date = core::io::inputLine(std::cin, "Дата (ГГГГ-ММ-ДД): ", "Clock::date");
    const std::string time = core::io::inputLine(std::cin, "Время (ЧЧ:ММ): ", "Clock::time");
    c.m.setTime(core::time::parseDateTime(date, time));
    printDone("время " + c.m.clockText());
    return Result::Continue;
}

Result timeMenu(BrowseCtx& c) {
    static const std::vector<MenuItem<BrowseCtx>> items = {
        {"Показать время", [](BrowseCtx& c) { printNow(c.m); return Result::Continue; }},
        {"Задать дату и время", setTime},
        {"+15 минут", [](BrowseCtx& c) { return advance(c, 15, 0); }},
        {"+1 час", [](BrowseCtx& c) { return advance(c, 60, 0); }},
        {"+1 день", [](BrowseCtx& c) { return advance(c, 0, 1); }},
        {"Ближайшие рейсы", showUpcoming},
    };
    runMenu("Модельное время", c, items, "Назад");
    return Result::Continue;
}

// ---------- Поиск ----------

Result searchRoutes(BrowseCtx& c) {
    app::RouteFilter filter;
    auto ask = [](const char* question) { return core::io::inputBool(std::cin, question, "menu::filter"); };
    if (ask("Задать станцию отправления (1 - да, 0 - нет): "))
        filter.from = core::io::inputLine(std::cin, "Откуда: ", "Route::stationName");
    if (ask("Задать станцию прибытия (1 - да, 0 - нет): "))
        filter.to = core::io::inputLine(std::cin, "Куда: ", "Route::stationName");
    if (ask("Задать дату (1 - да, 0 - нет): "))
        filter.date = core::io::inputLine(std::cin, "Дата (ГГГГ-ММ-ДД): ", "Route::departureDate");
    if (ask("Задать время, не раньше (1 - да, 0 - нет): "))
        filter.timeFrom = core::io::inputLine(std::cin, "Не раньше (ЧЧ:ММ): ", "Route::departureTime");
    if (ask("Только со свободными местами (1 - да, 0 - нет): "))
        filter.minFreeSeats = core::io::inputInt(std::cin, "Сколько мест нужно: ", "menu::minSeats", 1);
    if (ask("Ограничить цену (1 - да, 0 - нет): "))
        filter.maxPrice = askMoney("Максимальная цена, BYN: ", "menu::maxPrice");
    if (ask("Задать тип рейса (1 - да, 0 - нет): "))
        filter.kind = core::io::inputInt(std::cin,
            "Тип (1 - пригородный, 2 - дальний, 3 - экспресс, 4 - зональный, 5 - скоростной, 6 - ночной): ",
            "menu::kind", 1, 6);
    const int order = core::io::inputInt(std::cin,
        "Сортировка (1 - по отправлению, 2 - по цене, 3 - по свободным местам): ", "menu::order", 1, 3);

    const app::RouteView found = c.m.findRoutes(filter, static_cast<app::SortMode>(order));
    printRouteTable(c.m, found, filter.from, filter.to);
    std::cout << "Найдено рейсов: " << found.size() << '\n';
    return Result::Continue;
}

Result showDetails(BrowseCtx& c) {
    const Route* r = c.m.findRoute(askId("ID рейса: ", "Route::id"));
    if (!r) {
        printWarning("рейс не найден.");
        return Result::Continue;
    }
    r->printTableHeader(std::cout);
    std::cout << '\n' << *r << '\n';
    printRoutePath(*r);
    return Result::Continue;
}

void browseMenu(app::ScheduleManager& m) {
    static const std::vector<MenuItem<BrowseCtx>> items = {
        {"Все рейсы (по видам)", [](BrowseCtx& c) { printNow(c.m); printRoutes(c.m); return Result::Continue; }},
        {"Поиск по параметрам", searchRoutes},
        {"Подробно о рейсе", showDetails},
        {"Модельное время", timeMenu, false},
    };
    BrowseCtx ctx{m};
    runMenu("Просмотр и поиск", ctx, items, "Назад");
}

// ---------- Клиент ----------

Result buyTicket(ClientCtx& c) {
    app::RouteFilter filter;
    filter.from = core::io::inputLine(std::cin, "Откуда: ", "Route::stationName");
    filter.to = core::io::inputLine(std::cin, "Куда: ", "Route::stationName");
    const app::RouteView found = c.m.findRoutes(filter, app::SortMode::ByDeparture);
    if (found.empty()) {
        printWarning("прямых рейсов между этими станциями нет.");
        return Result::Continue;
    }
    std::cout << "Прямые рейсы (цена за место на участке):\n";
    printRouteTable(c.m, found, filter.from, filter.to);

    const int routeId = askId("ID рейса: ", "Route::id");
    const int count = core::io::inputInt(std::cin, "Количество мест: ", "Route::bookSeats", 1);
    const Route* route = c.m.findRoute(routeId);
    if (route) {
        std::cout << "К оплате: " << core::io::formatMoney(c.m.priceFor(*route, filter.from, filter.to) * count) << " BYN\n";
    }
    if (!core::io::inputBool(std::cin, "Подтвердить покупку (1 - да, 0 - нет): ", "menu::confirm")) {
        printWarning("покупка отменена.");
        return Result::Continue;
    }
    const Money total = c.m.buyTicket(c.client, routeId, filter.from, filter.to, count);
    printDone("куплено мест " + std::to_string(count) + " на " + core::io::formatMoney(total) +
              " BYN, остаток " + core::io::formatMoney(c.client.getBalance()) + " BYN");
    return Result::Continue;
}

Result clientBalance(ClientCtx& c) {
    std::cout << "Баланс: " << core::io::formatMoney(c.client.getBalance()) << " BYN\n";
    if (core::io::inputBool(std::cin, "Пополнить (1 - да, 0 - нет): ", "menu::topUp")) {
        c.client.setBalance(c.client.getBalance() + askMoney("Сумма пополнения, BYN: ", "Client::balance"));
        printDone("баланс " + core::io::formatMoney(c.client.getBalance()) + " BYN");
    }
    return Result::Continue;
}

Result cancelTicket(ClientCtx& c) {
    printTickets(c.m, c.client);
    const int id = askId("ID билета для возврата: ", "Ticket::id");
    if (!core::io::inputBool(std::cin, "Вернуть билет (1 - да, 0 - нет): ", "menu::confirm")) {
        printWarning("возврат отменён.");
        return Result::Continue;
    }
    const Money refund = c.m.cancelTicket(c.client, id);
    printDone("билет возвращён, на баланс вернулось " + core::io::formatMoney(refund) + " BYN");
    return Result::Continue;
}

// ---------- Администратор ----------

Result addRoute(AdminCtx& c) {
    std::cout << "Типы рейсов:\n1. Пригородный\n2. Дальнего следования\n3. Пригородный экспресс\n"
                 "4. Пригородный зональный\n5. Скоростной\n6. Ночной\n";
    auto route = readRoute(static_cast<RouteKind>(core::io::inputInt(std::cin, "Тип рейса: ", "menu::routeType", 1, 6)));
    const int id = route->getId();
    c.m.addRoute(std::move(route));
    printRoutePath(*c.m.findRoute(id));
    printDone("рейс добавлен");
    return Result::Continue;
}

Result editRoute(AdminCtx& c) {
    // Route::edit() вызывается виртуально внутри менеджера
    const bool changed = c.m.editRoute(askId("ID рейса: ", "Route::id"));
    if (changed) printDone("рейс изменён");
    else printWarning("изменений нет.");
    return Result::Continue;
}

Result routesMenu(AdminCtx& c) {
    static const std::vector<MenuItem<AdminCtx>> items = {
        {"Показать", [](AdminCtx& c) { printRoutes(c.m); return Result::Continue; }},
        {"Добавить", addRoute},
        {"Изменить", editRoute},
        {"Удалить", [](AdminCtx& c) {
            c.m.removeRoute(askId("ID рейса для удаления: ", "Route::id"));
            printDone("рейс удалён");
            return Result::Continue;
        }},
    };
    runMenu("Рейсы", c, items, "Назад");
    return Result::Continue;
}

Result usersMenu(AdminCtx& c) {
    static const std::vector<MenuItem<AdminCtx>> items = {
        {"Показать", [](AdminCtx& c) { printUsers(c.m.getPeople()); return Result::Continue; }},
        {"Добавить администратора", [](AdminCtx& c) {
            c.m.addPerson(readPerson(c.m, PersonRole::Admin)); printDone("пользователь добавлен"); return Result::Continue; }},
        {"Добавить клиента", [](AdminCtx& c) {
            c.m.addPerson(readPerson(c.m, PersonRole::Client)); printDone("пользователь добавлен"); return Result::Continue; }},
        {"Удалить", [](AdminCtx& c) {
            c.m.removePerson(askId("ID пользователя для удаления: ", "Person::id"), c.admin.getId());
            printDone("пользователь удалён");
            return Result::Continue;
        }},
        {"Пополнить баланс клиента", [](AdminCtx& c) {
            auto* client = dynamic_cast<Client*>(c.m.findPerson(askId("ID клиента: ", "Person::id")));
            if (!client) { printWarning("клиент не найден."); return Result::Continue; }
            client->setBalance(client->getBalance() + askMoney("Сумма пополнения, BYN: ", "Client::balance"));
            printDone("баланс " + core::io::formatMoney(client->getBalance()) + " BYN");
            return Result::Continue;
        }},
        {"Изменить пользователя", [](AdminCtx& c) {
            Person* user = c.m.findPerson(askId("ID пользователя для изменения: ", "Person::id"));
            if (!user) { printWarning("пользователь не найден."); return Result::Continue; }
            user->edit([&c](const std::string& login) { return c.m.loginTaken(login); });  // виртуальный edit
            printDone("пользователь обновлён");
            return Result::Continue;
        }},
    };
    runMenu("Пользователи", c, items, "Назад");
    return Result::Continue;
}

} // namespace

template <typename Role>
void Menu<Role>::runAdmin(Admin& admin) {
    static const std::vector<MenuItem<AdminCtx>> items = {
        {"Рейсы", routesMenu, false},
        {"Пользователи", usersMenu, false},
        {"Просмотр и поиск", [](AdminCtx& c) { browseMenu(c.m); return Result::Continue; }, false},
        {"Статистика", [](AdminCtx& c) { printStatistics(c.m); return Result::Continue; }},
        {"Сохранить данные", [](AdminCtx& c) { c.m.saveAll(); printDone("данные сохранены в папку data/"); return Result::Continue; }},
        {"Загрузить данные", [](AdminCtx& c) {
            c.m.reloadAll();
            c.m.ensureDefaultAdmin();
            printDone("данные заменены, войдите заново");
            return Result::Exit;  // ссылка на администратора могла устареть
        }},
        {"Отменить последнее действие", [](AdminCtx& c) {
            if (c.m.undoLast()) printDone("последнее действие отменено");
            else printWarning("нет действий для отмены.");
            return Result::Continue;
        }},
        {"Журнал действий", [](AdminCtx& c) { printJournal(c.m.getJournal()); return Result::Continue; }},
    };
    AdminCtx ctx{manager, admin};
    runMenu("Администратор: " + admin.getName(), ctx, items, "Выйти из аккаунта");
}

template <typename Role>
void Menu<Role>::runClient(Client& client) {
    static const std::vector<MenuItem<ClientCtx>> items = {
        {"Просмотр и поиск рейсов", [](ClientCtx& c) { browseMenu(c.m); return Result::Continue; }, false},
        {"Купить билет", buyTicket},
        {"Мои билеты", [](ClientCtx& c) { printTickets(c.m, c.client); return Result::Continue; }},
        {"Вернуть билет", cancelTicket},
        {"Баланс", clientBalance},
    };
    ClientCtx ctx{manager, client};
    runMenu("Клиент: " + client.getName(), ctx, items, "Выйти из аккаунта");
}

template class Menu<Admin>;
template class Menu<Client>;

} // namespace ui
