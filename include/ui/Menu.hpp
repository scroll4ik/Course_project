// include/ui/Menu.hpp
#pragma once

#include <iostream>
#include <string>
#include <type_traits>

#include "app/ScheduleManager.hpp"
#include "core/io/SafeInput.hpp"
#include "domain/users/Admin.hpp"
#include "domain/users/Client.hpp"

namespace ui {

// Шаблонное меню режима работы: Menu<Admin> или Menu<Client>.
// Вход общий, а набор пунктов выбирается по типу роли.
template <typename Role>
class Menu {
public:
    explicit Menu(app::ScheduleManager& manager) : manager(manager) {}

    void run() {
        const std::string login = core::io::inputLine(std::cin, "Логин: ", "Login::login");
        const std::string password = core::io::inputLine(std::cin, "Пароль: ", "Login::password");
        Role* user = manager.template authenticate<Role>(login, password);
        if (!user) {
            std::cout << "Неверный логин, пароль или роль.\n";
            return;
        }
        if constexpr (std::is_same_v<Role, domain::Admin>) {
            runAdmin(*user);
        } else {
            runClient(*user);
        }
    }

private:
    // Пункты администратора
    void runAdmin(domain::Admin& admin);
    void routesMenu();
    void usersMenu(const domain::Admin& admin);
    void addRoute();
    void editRoute();
    void editUser();
    void topUpClient();

    // Пункты клиента
    void runClient(domain::Client& client);
    void buyTicket(domain::Client& client);
    void showBalance(domain::Client& client);

    // Общие пункты
    void browseMenu();
    void searchRoutes();
    void showUpcoming();
    void showRouteDetails();

    app::ScheduleManager& manager;
};

// Тела методов в Menu.cpp, там же явная инстанциация для двух ролей
extern template class Menu<domain::Admin>;
extern template class Menu<domain::Client>;

} // namespace ui
