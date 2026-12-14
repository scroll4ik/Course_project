// include/domain/users/Client.hpp
#pragma once

#include "domain/users/Person.hpp"

namespace domain {

class Client : public Person {
public:
    Client();
    Client(int id, const std::string& name, const std::string& login,
           const std::string& password, double balance);

    double getBalance() const noexcept;
    void setBalance(double balance);

    PersonRole role() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void edit(const LoginTaken& loginTaken) override;

    friend std::ostream& operator<<(std::ostream& os, const Client& c);
    friend std::istream& operator>>(std::istream& is, Client& c);

private:
    double balance;
};

} // namespace domain