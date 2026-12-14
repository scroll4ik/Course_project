// src/domain/stations/HaltStation.cpp
#include "domain/stations/HaltStation.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

// [не используется] HaltStation::HaltStation(int id, std::string name, std::string city, int zoneNumber)
//     : Station(id, std::move(name), std::move(city)) {
//     setZoneNumber(zoneNumber);
// }

void HaltStation::setZoneNumber(int zoneNumber) {
    if (zoneNumber <= 0) {
        throw core::ValidationException("Номер зоны должен быть больше нуля",
                                        core::ErrorCode::NonPositiveValue, "HaltStation::zoneNumber");
    }
    this->zoneNumber = zoneNumber;
}

void HaltStation::printTableHeader(std::ostream& os) const {
    Station::printTableHeader(os);
    core::io::printCell(os, "Зона", 6);
}

void HaltStation::writeText(std::ostream& os) const {
    Station::writeText(os);
    os << '\n' << zoneNumber;
}

void HaltStation::readText(std::istream& is) {
    Station::readText(is);
    setZoneNumber(core::io::inputInt(is, "", "HaltStation::zoneNumber", 1));
}

std::ostream& operator<<(std::ostream& os, const HaltStation& s) {
    os << static_cast<const Station&>(s);
    core::io::printCell(os, std::to_string(s.zoneNumber), 6);
    return os;
}

std::istream& operator>>(std::istream& is, HaltStation& s) {
    is >> static_cast<Station&>(s);
    s.setZoneNumber(core::io::inputInt(is, "Номер тарифной зоны: ", "HaltStation::zoneNumber", 1));
    s.validate();
    return is;
}

void HaltStation::edit() {
    std::cout << "Что изменить:\n1. Общие поля станции\n2. Номер тарифной зоны\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "HaltStation::edit", 0, 2)) {
        case 1: Station::edit(); break;
        case 2: setZoneNumber(core::io::inputInt(std::cin, "Номер тарифной зоны (новое значение): ", "HaltStation::zoneNumber", 1)); break;
        default: break;
    }
}

} // namespace domain
