// src/main.cpp
#include <exception>
#include <iostream>

#include "app/ScheduleManager.hpp"
#include "core/io/ConsoleEncoding.hpp"
#include "core/io/SafeInput.hpp"
#include "ui/Console.hpp"
#include "ui/Menu.hpp"

namespace {
struct MainCtx { app::ScheduleManager& m; };
}

int main() {
    core::io::setupConsole(core::io::colorModeFromEnv());
    std::cout << std::unitbuf;
    std::cin.tie(&std::cout);

    app::ScheduleManager manager("data");
    try {
        manager.reloadAll();
        std::cout << "Загружено: пользователей " << manager.getPeople().size() << ".\n";
    } catch (const std::exception& ex) {
        ui::printError(std::string("данные не загружены: ") + ex.what());
    }
    if (manager.ensureDefaultAdmin()) {
        ui::printWarning("создан администратор по умолчанию: логин admin, пароль admin.");
    }

    using ui::MenuItem;
    using ui::MenuResult;
    static const std::vector<MenuItem<MainCtx>> items = {
        {"Войти как клиент", [](MainCtx& c) { ui::Menu<domain::Client>(c.m).run(); return MenuResult::Continue; }, false},
        {"Войти как администратор", [](MainCtx& c) { ui::Menu<domain::Admin>(c.m).run(); return MenuResult::Continue; }, false},
        {"Регистрация клиента", [](MainCtx& c) {
            c.m.addPerson(ui::readPerson(c.m, domain::PersonRole::Client));
            ui::printDone("регистрация завершена, войдите как клиент");
            return MenuResult::Continue;
        }},
    };
    MainCtx ctx{manager};
    ui::runMenu("Расписание поездов", ctx, items, "Выход", false);  // сообщения загрузки не стираем

    try {
        if (core::io::inputBool(std::cin, "Сохранить данные перед выходом (1 - да, 0 - нет): ", "menu::saveOnExit")) {
            manager.saveAll();
            ui::printDone("данные сохранены в папку data/");
        }
    } catch (const std::exception&) {}
    return 0;
}
