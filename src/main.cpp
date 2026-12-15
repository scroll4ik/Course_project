// src/main.cpp
#include <exception>
#include <iostream>

#include "app/ScheduleManager.hpp"
#include "core/io/ConsoleEncoding.hpp"
#include "core/io/SafeInput.hpp"
#include "ui/Console.hpp"
#include "ui/Menu.hpp"

int main() {
    core::io::setupUtf8Console();
    std::cout << std::unitbuf;
    std::cin.tie(&std::cout);

    app::ScheduleManager manager("data");

    // Загрузка: пользователи, затем рейсы каждого вида из своего файла
    try {
        manager.loadPersons();
        for (const domain::RouteKind kind : domain::kAllRouteKinds) manager.loadRoutes(kind);
        std::cout << "Загружено: рейсов " << manager.getRoutes().size()
                  << ", пользователей " << manager.getPeople().size() << ".\n";
    } catch (const std::exception& ex) {
        std::cout << "Данные не загружены: " << ex.what() << '\n';
    }
    if (manager.ensureDefaultAdmin()) {
        std::cout << "Создан администратор по умолчанию: логин admin, пароль admin.\n";
    }

    while (true) {
        std::cout << "\n=== Расписание поездов ===\n"
                     "1. Войти как клиент\n2. Войти как администратор\n"
                     "3. Регистрация клиента\n0. Выход\n";
        try {
            switch (core::io::inputInt(std::cin, "Выбор: ", "menu::main", 0, 3)) {
                case 1: ui::Menu<domain::Client>(manager).run(); break;
                case 2: ui::Menu<domain::Admin>(manager).run(); break;
                case 3:
                    manager.addPerson(ui::readPerson(manager, domain::PersonRole::Client));
                    std::cout << "Регистрация завершена, войдите как клиент.\n";
                    break;
                case 0:
                    if (core::io::inputBool(std::cin, "Сохранить данные перед выходом (1 - да, 0 - нет): ",
                                            "menu::saveOnExit")) {
                        manager.saveAll();
                        std::cout << "Данные сохранены в папку data/.\n";
                    }
                    return 0;
            }
        } catch (const std::exception& ex) {
            std::cout << "Ошибка: " << ex.what() << '\n';
        }
    }
}
