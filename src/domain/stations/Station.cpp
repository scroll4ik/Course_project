// src/domain/stations/Station.cpp
#include "domain/stations/Station.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

// [не используется] Station::Station(int id, std::string name, std::string city)
//     : id(id), name(std::move(name)), city(std::move(city)) {
//     validate();
// }

void Station::validate() const {
    if (id <= 0) {
        throw core::ValidationException("ID станции должен быть положительным",
                                        core::ErrorCode::NonPositiveValue, "Station::id");
    }
    if (name.empty() || city.empty()) {
        throw core::ValidationException("Название и город станции не могут быть пустыми",
                                        core::ErrorCode::EmptyValue, "Station::name");
    }
}

void Station::printTableHeader(std::ostream& os) const {
    os << '|';
    core::io::printCell(os, "ID", 5);
    core::io::printCell(os, "Станция", 20);
    core::io::printCell(os, "Город", 16);
}

void Station::writeText(std::ostream& os) const {
    os << id << '\n' << name << '\n' << city;
}

void Station::readText(std::istream& is) {
    id = core::io::inputInt(is, "", "Station::id", 1);
    name = core::io::inputLine(is, "", "Station::name");
    city = core::io::inputLine(is, "", "Station::city");
    validate();
}

std::ostream& operator<<(std::ostream& os, const Station& s) {
    os << '|';
    core::io::printCell(os, std::to_string(s.id), 5);
    core::io::printCell(os, s.name, 20);
    core::io::printCell(os, s.city, 16);
    return os;
}

std::istream& operator>>(std::istream& is, Station& s) {
    s.id = core::io::inputInt(is, "ID станции: ", "Station::id", 1);
    s.name = core::io::inputLine(is, "Название станции: ", "Station::name");
    s.city = core::io::inputLine(is, "Город: ", "Station::city");
    return is;
}


void Station::edit() {
    std::cout << "Что изменить:\n1. Название\n2. Город\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "Station::edit", 0, 2)) {
        case 1: name = core::io::inputLine(std::cin, "Новое название станции: ", "Station::name"); break;
        case 2: city = core::io::inputLine(std::cin, "Новый город: ", "Station::city"); break;
        default: break;
    }
}

} // namespace domain