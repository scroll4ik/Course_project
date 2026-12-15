// include/ui/Menu.hpp
#pragma once

#include <iostream>
#include <string>

#include "app/Data.hpp"
#include "core/io/SafeInput.hpp"
#include "storage/ScheduleStorage.hpp"
#include "ui/MenuItem.hpp"
#include "ui/RoleActions.hpp"

namespace ui {

// Меню роли: вход по логину и паролю, затем пункты, которые даёт RoleActions<Role>
template <typename Role>
class Menu {
public:
    Menu(app::Data& data, const storage::ScheduleStorage& store) : data(data), store(store) {}

    void run() {
        Role* user = login();
        if (!user) return;
        runMenu(std::string(RoleActions<Role>::title()) + ": " + user->getName(),
                RoleActions<Role>::items(data, *user, store), "Выйти из аккаунта");
    }

private:
    Role* login() {
        const std::string name = core::io::inputLine(std::cin, "Логин: ", "Login::login");
        const std::string password = core::io::inputLine(std::cin, "Пароль: ", "Login::password");
        for (const auto& person : data.users) {
            if (person->getLogin() != name || !person->checkPassword(password)) continue;
            if (auto* role = dynamic_cast<Role*>(person.get())) return role;
            std::cout << "У этого аккаунта другая роль.\n";
            return nullptr;
        }
        std::cout << "Неверный логин или пароль.\n";
        return nullptr;
    }

    app::Data& data;
    const storage::ScheduleStorage& store;
};

} // namespace ui
