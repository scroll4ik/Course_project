// src/ui/ClientActions.cpp
#include <iostream>

#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"
#include "ui/Browse.hpp"
#include "ui/Helpers.hpp"
#include "ui/RoleActions.hpp"
#include "ui/Routing.hpp"

namespace ui {

using namespace domain;
using app::Data;

namespace {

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
    d.journal.clear();  // откат правки рейса вернул бы старое число свободных мест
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

} // namespace

std::vector<MenuItem> RoleActions<Client>::items(Data& d, Client& client,
                                                 const storage::ScheduleStorage&) {
    return {
        {"Просмотр и поиск рейсов",     [&d] { browseMenu(d); }},
        {"Поиск пути (алгоритмы графа)",[&d] { graphMenu(d); }},
        {"Купить билет",                [&d, &client] { buyTicket(d, client); }},
        {"Баланс",                      [&client] { clientBalance(client); }},
    };
}

} // namespace ui
