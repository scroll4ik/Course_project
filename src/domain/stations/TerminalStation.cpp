// src/domain/stations/TerminalStation.cpp
#include "domain/stations/TerminalStation.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

// [не используется] TerminalStation::TerminalStation(int id, std::string name, std::string city, int platforms)
//     : Station(id, std::move(name), std::move(city)) {
//     setPlatforms(platforms);
// }

void TerminalStation::setPlatforms(int platforms) {
    if (platforms <= 0) {
        throw core::ValidationException("Число платформ должно быть больше нуля",
                                        core::ErrorCode::NonPositiveValue, "TerminalStation::platforms");
    }
    this->platforms = platforms;
}

void TerminalStation::printTableHeader(std::ostream& os) const {
    Station::printTableHeader(os);
    core::io::printCell(os, "Платформы", 10);
}

void TerminalStation::writeText(std::ostream& os) const {
    Station::writeText(os);
    os << '\n' << platforms;
}

void TerminalStation::readText(std::istream& is) {
    Station::readText(is);
    setPlatforms(core::io::inputInt(is, "", "TerminalStation::platforms", 1));
}

std::ostream& operator<<(std::ostream& os, const TerminalStation& s) {
    os << static_cast<const Station&>(s);
    core::io::printCell(os, std::to_string(s.platforms), 10);
    return os;
}

std::istream& operator>>(std::istream& is, TerminalStation& s) {
    is >> static_cast<Station&>(s);
    s.setPlatforms(core::io::inputInt(is, "Число платформ: ", "TerminalStation::platforms", 1));
    s.validate();
    return is;
}

void TerminalStation::edit() {
    std::cout << "Что изменить:\n1. Общие поля станции\n2. Число платформ\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "TerminalStation::edit", 0, 2)) {
        case 1: Station::edit(); break;
        case 2: setPlatforms(core::io::inputInt(std::cin, "Число платформ (новое значение): ", "TerminalStation::platforms", 1)); break;
        default: break;
    }
}

} // namespace domain
