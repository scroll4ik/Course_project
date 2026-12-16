// include/domain/users/Client.hpp
#pragma once

#include <vector>

#include "core/io/Format.hpp"
#include "domain/users/Person.hpp"
#include "domain/users/Ticket.hpp"


namespace domain {

class Client : public Person {
public:
    Client();
    Client(int id, const std::string& name, const std::string& login,
           const std::string& password, core::io::Money balance);

    core::io::Money getBalance() const noexcept;
    void setBalance(core::io::Money balance);

    // Билеты клиента; хранятся в tickets.txt отдельно от users.txt
    std::vector<Ticket> tickets;

    PersonRole role() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void printTableRow(std::ostream& os) const override;
    void writeText(std::ostream& os) const override;
    void edit(const LoginTaken& loginTaken) override;

    friend std::ostream& operator<<(std::ostream& os, const Client& c);
    friend std::istream& operator>>(std::istream& is, Client& c);
protected:
    void readColumns(core::io::RowReader& row) override;
private:
    core::io::Money balance;  // копейки
};

} // namespace domain
