// src/domain/stations/FreightStation.cpp
#include "domain/stations/FreightStation.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

FreightStation::FreightStation(int id, std::string name, std::string city, double warehouseCapacityKg)
    : Station(id, std::move(name), std::move(city)), warehouseCapacityKg(warehouseCapacityKg) {
    validateCapacity();
}

void FreightStation::validateCapacity() const {
    if (warehouseCapacityKg <= 0.0) {
        throw core::ValidationException("Вместимость склада должна быть больше нуля",
                                        core::ErrorCode::NonPositiveValue,
                                        "FreightStation::warehouseCapacityKg");
    }
}

void FreightStation::printTableHeader(std::ostream& os) const {
    Station::printTableHeader(os);
    core::io::printCell(os, "Склад (кг)", 12);
}


void FreightStation::writeText(std::ostream& os) const {
    Station::writeText(os);
    os << '\n' << warehouseCapacityKg;
}

void FreightStation::readText(std::istream& is) {
    Station::readText(is);
    warehouseCapacityKg = core::io::inputDouble(is, "", "FreightStation::warehouseCapacityKg", 0.1);
    validateCapacity();
}

std::ostream& operator<<(std::ostream& os, const FreightStation& s) {
    os << static_cast<const Station&>(s);
    core::io::printCell(os, core::io::formatDouble(s.warehouseCapacityKg, 1), 12);
    return os;
}

std::istream& operator>>(std::istream& is, FreightStation& s) {
    is >> static_cast<Station&>(s);
    s.warehouseCapacityKg = core::io::inputDouble(is, "Вместимость склада (т): ",
                                                 "FreightStation::capacity", 0.1);
    s.validate();
    return is;
}


void FreightStation::edit() {
    std::cout << "Что изменить:\n1. Общие поля станции\n2. Вместимость склада\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "FreightStation::edit", 0, 2)) {
        case 1: Station::edit(); break;
        case 2:
            warehouseCapacityKg = core::io::inputDouble(std::cin, "Новая вместимость склада: ",
                                                        "FreightStation::warehouseCapacityKg", 0.1);
            break;
        default: break;
    }
}

} // namespace domain