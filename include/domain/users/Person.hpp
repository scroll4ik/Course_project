// include/domain/users/Person.hpp
#pragma once

#include <functional>
#include <iostream>
#include <string>

#include "core/io/Table.hpp"

namespace domain {

enum class PersonRole { Admin = 1, Client = 2 };

class Person {
public:
    Person();
    Person(int id, const std::string& name, const std::string& login, const std::string& password);
    virtual ~Person() noexcept = default;

    PersonRole kind() const noexcept;
    int getId() const noexcept;
    const std::string& getName() const noexcept;
    const std::string& getLogin() const noexcept;
    bool checkPassword(const std::string& password) const noexcept;

    void setId(int id);
    void setName(const std::string& name);
    void setLogin(const std::string& login);
    void setPassword(const std::string& password);

    virtual PersonRole role() const noexcept = 0;
    virtual void printTableHeader(std::ostream& os) const;
    virtual void printTableRow(std::ostream& os) const;

    virtual void writeText(std::ostream& os) const;
    virtual void readText(std::istream& is);

    // Проверка, занят ли логин другим пользователем (список пользователей видит только вызывающий код)
    using LoginTaken = std::function<bool(const std::string&)>;
    virtual void edit(const LoginTaken& loginTaken);

    // Вывод через базовый тип: делегирует виртуальному printTableRow
    friend std::ostream& operator<<(std::ostream& os, const Person& p);
    friend std::istream& operator>>(std::istream& is, Person& p);

protected:
    // Столбцы строки пользователя; подкласс дописывает свои
    virtual void readColumns(core::io::RowReader& row);

private:
    int id;
    std::string name;
    std::string login;
    std::string password;
};

} // namespace domain