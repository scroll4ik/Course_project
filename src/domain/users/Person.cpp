// src/domain/users/Person.cpp
#include "domain/users/Person.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

Person::Person() : id(0), name(), login(), password() {}

Person::Person(int id, const std::string& name, const std::string& login,
               const std::string& password) : Person() {
    setId(id);
    setName(name);
    setLogin(login);
    setPassword(password);
}

PersonRole Person::kind() const noexcept { return role(); }
int Person::getId() const noexcept { return id; }
const std::string& Person::getName() const noexcept { return name; }
const std::string& Person::getLogin() const noexcept { return login; }
bool Person::checkPassword(const std::string& input) const noexcept { return password == input; }

void Person::setId(int id) {
    if (id <= 0) {
        throw core::ValidationException("ID пользователя должен быть положительным",
                                        core::ErrorCode::NonPositiveValue, "Person::id");
    }
    this->id = id;
}

void Person::setName(const std::string& name) {
    if (name.empty()) {
        throw core::ValidationException("Имя не может быть пустым",
                                        core::ErrorCode::EmptyValue, "Person::name");
    }
    this->name = name;
}

void Person::setLogin(const std::string& login) {
    if (login.empty() || login.find(' ') != std::string::npos) {
        throw core::ValidationException("Логин не должен быть пустым и содержать пробелы",
                                        core::ErrorCode::EmptyValue, "Person::login");
    }
    this->login = login;
}

void Person::setPassword(const std::string& password) {
    if (password.empty()) {
        throw core::ValidationException("Пароль не может быть пустым",
                                        core::ErrorCode::EmptyValue, "Person::password");
    }
    this->password = password;
}

void Person::printTableHeader(std::ostream& os) const {
    os << '|';
    core::io::printCell(os, "ID", 5, core::io::Align::Right);
    core::io::printCell(os, "Имя", 20);
    core::io::printCell(os, "Логин", 14);
}

// Строка таблицы: id | логин | пароль | имя
void Person::writeText(std::ostream& os) const {
    using core::io::kColumnSep;
    os << id << kColumnSep << core::io::cleanCell(login) << kColumnSep << core::io::cleanCell(password)
       << kColumnSep << core::io::cleanCell(name);
}

void Person::readText(std::istream& is) {
    core::io::RowReader row(core::io::readRowLine(is, "Person::row"));
    readColumns(row);
}

void Person::readColumns(core::io::RowReader& row) {
    setId(row.nextInt("Person::id"));
    setLogin(row.next("Person::login"));
    setPassword(row.next("Person::password"));
    setName(row.next("Person::name"));
}

void Person::printTableRow(std::ostream& os) const {
    os << '|';
    core::io::printCell(os, std::to_string(id), 5, core::io::Align::Right);
    core::io::printCell(os, name, 20);
    core::io::printCell(os, login, 14);
}

std::ostream& operator<<(std::ostream& os, const Person& p) {
    p.printTableRow(os);
    return os;
}

std::istream& operator>>(std::istream& is, Person& p) {
    p.setId(core::io::inputInt(is, "Введите ID: ", "Person::id", 1));
    p.setName(core::io::inputLine(is, "Введите имя: ", "Person::name"));
    p.setLogin(core::io::inputLine(is, "Введите логин: ", "Person::login"));
    p.setPassword(core::io::inputLine(is, "Введите пароль: ", "Person::password"));
    return is;
}

// ---------------------------------------------------------------- edit

void Person::edit(const LoginTaken& loginTaken) {
    std::cout << "Что изменить:\n1. Имя\n2. Логин\n3. Пароль\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "Person::edit", 0, 3)) {
        case 1: setName(core::io::inputLine(std::cin, "Новое имя: ", "Person::name")); break;
        case 2: {
            const std::string newLogin = core::io::inputLine(std::cin, "Новый логин: ", "Person::login");
            if (newLogin != login && loginTaken && loginTaken(newLogin)) {
                throw core::ValidationException("Пользователь с таким логином уже существует",
                                                core::ErrorCode::ValueOutOfRange, "Person::login");
            }
            setLogin(newLogin);
            break;
        }
        case 3: {
            const std::string newPassword = core::io::inputLine(std::cin, "Новый пароль: ", "Person::password");
            const std::string repeat = core::io::inputLine(std::cin, "Повторите пароль: ", "Person::password");
            if (newPassword != repeat) {
                throw core::ValidationException("Пароли не совпадают",
                                                core::ErrorCode::ValidationError, "Person::password");
            }
            setPassword(newPassword);
            break;
        }
        default: break;
    }
}

} // namespace domain