// src/main.cpp
#include <exception>
#include <iostream>

#include "app/Data.hpp"
#include "core/io/ConsoleEncoding.hpp"
#include "core/io/SafeInput.hpp"
#include "domain/users/Admin.hpp"
#include "domain/users/Client.hpp"
#include "storage/ScheduleStorage.hpp"
#include "ui/Helpers.hpp"
#include "ui/Menu.hpp"

int main() {
    core::io::setupUtf8Console();
    std::cout << std::unitbuf;
    std::cin.tie(&std::cout);

    app::Data data;
    const storage::ScheduleStorage store("data");

    // Загрузка: пользователи, станции, затем рейсы каждого вида из своего файла
    try {
        data.users = store.loadPersonsText();
        data.stations = store.loadStationsText();
        for (const domain::RouteKind kind : domain::kAllRouteKinds) {
            store.loadRoutesText(kind, data.stations, data.routes);
        }
        std::cout << "Загружено: станций " << data.stations.size() << ", рейсов " << data.routes.size()
                  << ", пользователей " << data.users.size() << ".\n";
    } catch (const std::exception& ex) {
        std::cout << "Данные не загружены: " << ex.what() << "\nЗапуск с пустой базой.\n";
        data = app::Data();
    }
    app::ensureDefaultAdmin(data);

    while (true) {
        std::cout << "\n=== Расписание поездов ===\n"
                     "1. Войти как клиент\n2. Войти как администратор\n"
                     "3. Регистрация клиента\n0. Выход\n";
        try {
            switch (core::io::inputInt(std::cin, "Выбор: ", "menu::main", 0, 3)) {
                case 1: ui::Menu<domain::Client>(data, store).run(); break;
                case 2: ui::Menu<domain::Admin>(data, store).run(); break;
                case 3: ui::registerClient(data); break;
                case 0:
                    if (core::io::inputBool(std::cin, "Сохранить данные перед выходом (1 - да, 0 - нет): ",
                                            "menu::saveOnExit")) {
                        store.savePersonsText(data.users);
                        store.saveStationsText(data.stations);
                        for (const domain::RouteKind kind : domain::kAllRouteKinds) {
                            store.saveRoutesText(kind, data.routes);
                        }
                        std::cout << "Данные сохранены в папку data/.\n";
                    }
                    return 0;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}
