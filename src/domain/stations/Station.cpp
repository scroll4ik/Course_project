// src/domain/stations/Station.cpp
#include "domain/stations/Station.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

Station::Station(int id, std::string name, std::string city)
    : id(id), name(std::move(name)), city(std::move(city)) {
    validate();
}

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
    core::io::printCell(os, "Тип", 13);
}

void Station::printRow(std::ostream& os) const {
    os << '|';
    core::io::printCell(os, std::to_string(id), 5);
    core::io::printCell(os, name, 20);
    core::io::printCell(os, city, 16);
    core::io::printCell(os, kind() == StationKind::Passenger ? "Пассажирская" : "Грузовая", 13);
}

void Station::readFields(std::istream& is) {
    id = core::io::inputInt(is, "ID станции: ", "Station::id", 1);
    name = core::io::inputLine(is, "Название: ", "Station::name");
    city = core::io::inputLine(is, "Город: ", "Station::city");
    validate();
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



} // namespace domain