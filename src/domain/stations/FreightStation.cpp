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

void FreightStation::printRow(std::ostream& os) const {
    Station::printRow(os);
    core::io::printCell(os, core::io::formatDouble(warehouseCapacityKg, 1), 12);
}

void FreightStation::readFields(std::istream& is) {
    Station::readFields(is);
    warehouseCapacityKg = core::io::inputDouble(is, "Вместимость склада (кг): ",
                                                "FreightStation::warehouseCapacityKg", 0.1);
    validateCapacity();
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



} // namespace domain