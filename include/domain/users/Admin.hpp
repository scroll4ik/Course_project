// include/domain/users/Admin.hpp
#pragma once

#include "domain/users/Person.hpp"

namespace domain {

class Admin : public Person {
public:
    Admin() = default;
    Admin(int id, const std::string& name, const std::string& login, const std::string& password)
        : Person(id, name, login, password) {}

    PersonRole role() const noexcept override { return PersonRole::Admin; }
};

} // namespace domain