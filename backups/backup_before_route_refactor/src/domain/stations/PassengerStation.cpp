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

void PassengerStation::writeText(std::ostream& os) const {
    Station::writeText(os);
    os << '\n' << platforms;
}

void PassengerStation::readText(std::istream& is) {
    Station::readText(is);
    platforms = core::io::inputInt(is, "", "PassengerStation::platforms", 1);
    validatePlatforms();
}

std::ostream& operator<<(std::ostream& os, const PassengerStation& s) {
    os << static_cast<const Station&>(s);
    core::io::printCell(os, std::to_string(s.platforms), 10);
    return os;
}

std::istream& operator>>(std::istream& is, PassengerStation& s) {
    is >> static_cast<Station&>(s);
    s.platforms = core::io::inputInt(is, "Число платформ: ", "PassengerStation::platforms", 1);
    s.validate();
    return is;
}

void PassengerStation::edit() {
    std::cout << "Что изменить:\n1. Общие поля станции\n2. Число платформ\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "PassengerStation::edit", 0, 2)) {
        case 1: Station::edit(); break;
        case 2: platforms = core::io::inputInt(std::cin, "Новое число платформ: ", "PassengerStation::platforms", 1); break;
        default: break;
    }
}

} // namespace domain