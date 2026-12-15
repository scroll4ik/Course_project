// include/ui/RoleActions.hpp
#pragma once

#include <vector>

#include "app/Data.hpp"
#include "domain/users/Admin.hpp"
#include "domain/users/Client.hpp"
#include "storage/ScheduleStorage.hpp"
#include "ui/MenuItem.hpp"

namespace ui {

// Для каждой роли своя специализация: заголовок и пункты меню
template <typename Role>
struct RoleActions;

template <>
struct RoleActions<domain::Admin> {
    static const char* title() { return "Администратор"; }
    static std::vector<MenuItem> items(app::Data& data, domain::Admin& admin,
                                       const storage::ScheduleStorage& store);
};

template <>
struct RoleActions<domain::Client> {
    static const char* title() { return "Клиент"; }
    static std::vector<MenuItem> items(app::Data& data, domain::Client& client,
                                       const storage::ScheduleStorage& store);
};

} // namespace ui
