#include "domain/trains/PassengerTrain.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"
#include "core/io/Format.hpp"

namespace domain {

PassengerTrain::PassengerTrain()
    : Train(), totalSeats(0), basePricePerKm(0.0) {}

PassengerTrain::PassengerTrain(int id, const std::string& name, double speed,
                               int totalSeats, double basePricePerKm)
    : Train(id, name, speed), totalSeats(0), basePricePerKm(0.0) {
    setTotalSeats(totalSeats);
    setBasePricePerKm(basePricePerKm);
}

int PassengerTrain::getTotalSeats() const noexcept { return totalSeats; }
double PassengerTrain::getBasePricePerKm() const noexcept { return basePricePerKm; }

void PassengerTrain::setTotalSeats(int totalSeats) {
    if (totalSeats <= 0) {
        throw core::ValidationException(
            "Количество мест должно быть больше нуля",
            core::ErrorCode::NonPositiveValue,
            "PassengerTrain::totalSeats");
    }
    this->totalSeats = totalSeats;
}

void PassengerTrain::setBasePricePerKm(double basePricePerKm) {
    if (basePricePerKm <= 0.0) {
        throw core::ValidationException(
            "Базовая цена за км должна быть больше нуля",
            core::ErrorCode::NonPositiveValue,
            "PassengerTrain::basePricePerKm");
    }
    this->basePricePerKm = basePricePerKm;
}

TrainKind PassengerTrain::kind() const noexcept { return TrainKind::Passenger; }

// ---------------------------------------------------------------- console

void PassengerTrain::printTableHeader(std::ostream& os) const {
    Train::printTableHeader(os);
    core::io::printCell(os, "Места", 7);
    core::io::printCell(os, "Цена/км", 9);
}

std::istream& operator>>(std::istream& is, PassengerTrain& t) {
    is >> static_cast<Train&>(t);
    t.setTotalSeats(core::io::inputInt(
        is, "Введите количество мест: ", "PassengerTrain::totalSeats"));
    t.setBasePricePerKm(core::io::inputDouble(
        is, "Введите базовую цену за км: ", "PassengerTrain::basePricePerKm"));
    return is;
}

std::ostream& operator<<(std::ostream& os, const PassengerTrain& t) {
    os << static_cast<const Train&>(t);
    core::io::printCell(os, std::to_string(t.totalSeats), 7);
    core::io::printCell(os, core::io::formatDouble(t.basePricePerKm, 2), 9);
    return os;
}

// ---------------------------------------------------------------- files

void PassengerTrain::writeText(std::ostream& os) const {
    Train::writeText(os);
    os << ' ' << totalSeats << ' ' << basePricePerKm;
}

void PassengerTrain::readText(std::istream& is) {
    Train::readText(is);
    setTotalSeats(core::io::inputInt(is, "", "PassengerTrain::totalSeats"));
    setBasePricePerKm(core::io::inputDouble(is, "", "PassengerTrain::basePricePerKm"));
}


// ---------------------------------------------------------------- edit

void PassengerTrain::edit() {
    std::cout << "Что изменить:\n1. Общие поля поезда\n2. Количество мест\n3. Цену за км\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "PassengerTrain::edit", 0, 3)) {
        case 1: Train::edit(); break;
        case 2: setTotalSeats(core::io::inputInt(std::cin, "Новое количество мест: ", "PassengerTrain::totalSeats")); break;
        case 3: setBasePricePerKm(core::io::inputDouble(std::cin, "Новая цена за км: ", "PassengerTrain::basePricePerKm")); break;
        default: break;
    }
}

} // namespace domain