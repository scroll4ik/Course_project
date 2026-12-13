// src/domain/stations/PassengerStation.cpp
#include "domain/stations/PassengerStation.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

PassengerStation::PassengerStation(int id, std::string name, std::string city, int platforms)
    : Station(id, std::move(name), std::move(city)), platforms(platforms) {
    validatePlatforms();
}

void PassengerStation::validatePlatforms() const {
    if (platforms <= 0) {
        throw core::ValidationException("Число платформ должно быть больше нуля",
                                        core::ErrorCode::NonPositiveValue,
                                        "PassengerStation::platforms");
    }
}

void PassengerStation::printTableHeader(std::ostream& os) const {
    Station::printTableHeader(os);
    core::io::printCell(os, "Платформы", 10);
}

void PassengerStation::printRow(std::ostream& os) const {
    Station::printRow(os);
    core::io::printCell(os, std::to_string(platforms), 10);
}

void PassengerStation::readFields(std::istream& is) {
    Station::readFields(is);
    platforms = core::io::inputInt(is, "Число платформ: ", "PassengerStation::platforms", 1);
    validatePlatforms();
}

void PassengerStation::writeText(std::ostream& os) const {
    Station::writeText(os);
    os << '\n' << platforms;
}

void PassengerStation::readText(std::istream& is) {
    Station::readText(is);
    platforms = core::io::inputInt(is, "", "PassengerStation::platforms", 1);
    validatePlatforms();
}



} // namespace domain