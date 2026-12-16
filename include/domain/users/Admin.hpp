// include/domain/users/Admin.hpp
#pragma once

#include "domain/users/Person.hpp"

namespace domain {

class Admin : public Person {
public:
    Admin();
    Admin(int id, const std::string& name, const std::string& login, const std::string& password);

    PersonRole role() const noexcept override;
};

} // namespace domain
