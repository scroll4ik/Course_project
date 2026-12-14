// src/domain/users/Client.cpp
#include "domain/users/Client.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

Client::Client() : Person(), balance(0.0) {}

Client::Client(int id, const std::string& name, const std::string& login,
               const std::string& password, double balance)
    : Person(id, name, login, password), balance(0.0) {
    setBalance(balance);
}

double Client::getBalance() const noexcept { return balance; }

void Client::setBalance(double balance) {
    if (balance < 0.0) {
        throw core::ValidationException("Баланс не может быть отрицательным",
                                        core::ErrorCode::ValueOutOfRange, "Client::balance");
    }
    this->balance = balance;
}

PersonRole Client::role() const noexcept { return PersonRole::Client; }

void Client::printTableHeader(std::ostream& os) const {
    Person::printTableHeader(os);
    core::io::printCell(os, "Баланс", 12);
}

void Client::writeText(std::ostream& os) const {
    Person::writeText(os);
    os << '\n' << balance;
}

void Client::readText(std::istream& is) {
    Person::readText(is);
    setBalance(core::io::inputDouble(is, "", "Client::balance", 0.0));
}

std::ostream& operator<<(std::ostream& os, const Client& c) {
    os << static_cast<const Person&>(c);
    core::io::printCell(os, core::io::formatDouble(c.balance, 2), 12);
    return os;
}

std::istream& operator>>(std::istream& is, Client& c) {
    is >> static_cast<Person&>(c);
    c.setBalance(core::io::inputDouble(is, "Начальный баланс: ", "Client::balance", 0.0));
    return is;
}

void Client::edit(const LoginTaken& loginTaken) {
    std::cout << "Что изменить:\n1. Общие поля пользователя\n2. Баланс\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "Client::edit", 0, 2)) {
        case 1: Person::edit(loginTaken); break;
        case 2: setBalance(core::io::inputDouble(std::cin, "Новый баланс: ", "Client::balance", 0.0)); break;
        default: break;
    }
}

} // namespace domain