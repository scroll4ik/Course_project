// src/domain/users/Admin.cpp
#include "domain/users/Admin.hpp"

namespace domain {

Admin::Admin() = default;

Admin::Admin(int id, const std::string& name, const std::string& login, const std::string& password)
    : Person(id, name, login, password) {}

PersonRole Admin::role() const noexcept { return PersonRole::Admin; }

} // namespace domain
