// src/domain/users/Client.cpp
#include "domain/users/Client.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

using core::io::Money;

Client::Client() : Person(), balance(0) {}

Client::Client(int id, const std::string& name, const std::string& login,
               const std::string& password, Money balance)
    : Person(id, name, login, password), balance(0) {
    setBalance(balance);
}

Money Client::getBalance() const noexcept { return balance; }

void Client::setBalance(Money balance) {
    if (balance < 0) {
        throw core::ValidationException("Баланс не может быть отрицательным",
                                        core::ErrorCode::ValueOutOfRange, "Client::balance");
    }
    this->balance = balance;
}

PersonRole Client::role() const noexcept { return PersonRole::Client; }

void Client::printTableHeader(std::ostream& os) const {
    Person::printTableHeader(os);
    core::io::printCell(os, "Баланс, BYN", 12, core::io::Align::Right);
}

void Client::printTableRow(std::ostream& os) const {
    Person::printTableRow(os);
    core::io::printCell(os, core::io::formatMoney(balance), 12, core::io::Align::Right);
}

// В файле баланс в рублях с копейками - формат users.txt не меняется
void Client::writeText(std::ostream& os) const {
    Person::writeText(os);
    os << core::io::kColumnSep << core::io::formatMoney(balance);
}

void Client::readColumns(core::io::RowReader& row) {
    Person::readColumns(row);
    setBalance(core::io::toMoney(row.nextDouble("Client::balance")));
}

std::ostream& operator<<(std::ostream& os, const Client& c) {
    c.printTableRow(os);
    return os;
}

std::istream& operator>>(std::istream& is, Client& c) {
    is >> static_cast<Person&>(c);
    c.setBalance(core::io::toMoney(core::io::inputDouble(is, "Начальный баланс, BYN: ", "Client::balance", 0.0)));
    return is;
}

void Client::edit(const LoginTaken& loginTaken) {
    std::cout << "Что изменить:\n1. Общие поля пользователя\n2. Баланс\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "Client::edit", 0, 2)) {
        case 1: Person::edit(loginTaken); break;
        case 2: setBalance(core::io::toMoney(core::io::inputDouble(std::cin, "Новый баланс, BYN: ", "Client::balance", 0.0))); break;
        default: break;
    }
}

} // namespace domain
