// include/ui/Menu.hpp
#pragma once

#include <functional>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

#include "app/ScheduleManager.hpp"
#include "core/io/SafeInput.hpp"
#include "domain/users/Admin.hpp"
#include "domain/users/Client.hpp"
#include "ui/Console.hpp"

namespace ui {

enum class MenuResult { Continue, Exit };

// Пункт меню: подпись и обработчик, получающий контекст экрана
template <typename Context>
struct MenuItem {
    std::string label;
    std::function<MenuResult(Context&)> action;
    bool pause = true;  // ждать Enter перед очисткой экрана; для подменю не нужно
};

// Общий исполнитель: печатает 1..N и 0, проверяет номер, вызывает обработчик,
// ошибки выводит в одном месте. О рейсах и пользователях ничего не знает.
template <typename Context>
void runMenu(const std::string& title, Context& context, const std::vector<MenuItem<Context>>& items,
             const std::string& zeroLabel, bool clearFirst = true) {
    bool first = true;
    while (true) {
        if (clearFirst || !first) core::io::clearScreen();  // на экране остаётся только нужное
        first = false;
        printHeading(title);
        for (std::size_t i = 0; i < items.size(); ++i) std::cout << i + 1 << ". " << items[i].label << '\n';
        std::cout << "0. " << zeroLabel << '\n';
        try {
            const int choice = core::io::inputInt(std::cin, "Выбор: ", "menu::choice", 0, static_cast<int>(items.size()));
            if (choice == 0) return;
            const MenuItem<Context>& item = items[choice - 1];
            const MenuResult result = item.action(context);
            if (item.pause) waitEnter();
            if (result == MenuResult::Exit) return;
        } catch (const std::exception& ex) {
            if (std::cin.eof()) return;  // ввод закончился - выходим из всех меню
            printError(ex.what());
            waitEnter();
        }
    }
}

// Шаблонное меню режима работы: Menu<Admin> или Menu<Client>. Вход общий, набор пунктов зависит от роли.
template <typename Role>
class Menu {
public:
    explicit Menu(app::ScheduleManager& manager) : manager(manager) {}

    void run() {
        const std::string login = core::io::inputLine(std::cin, "Логин: ", "Login::login");
        const std::string password = core::io::inputLine(std::cin, "Пароль: ", "Login::password");
        Role* user = manager.template authenticate<Role>(login, password);
        if (!user) {
            printError("неверный логин, пароль или роль.");
            waitEnter();
            return;
        }
        if constexpr (std::is_same_v<Role, domain::Admin>) runAdmin(*user);
        else runClient(*user);
    }

private:
    void runAdmin(domain::Admin& admin);
    void runClient(domain::Client& client);

    app::ScheduleManager& manager;
};

extern template class Menu<domain::Admin>;
extern template class Menu<domain::Client>;

} // namespace ui
