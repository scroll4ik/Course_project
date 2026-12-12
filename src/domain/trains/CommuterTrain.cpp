// src/domain/trains/CommuterTrain.cpp
#include "domain/trains/CommuterTrain.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"
#include "core/io/Format.hpp"

namespace domain {

CommuterTrain::CommuterTrain() : PassengerTrain(), flatFee(0.0) {}

CommuterTrain::CommuterTrain(int id, const std::string& name, double speed,
                             int totalSeats, double basePricePerKm, double flatFee)
    : PassengerTrain(id, name, speed, totalSeats, basePricePerKm), flatFee(0.0) {
    setFlatFee(flatFee);
}

double CommuterTrain::getFlatFee() const noexcept { return flatFee; }

void CommuterTrain::setFlatFee(double flatFee) {
    if (flatFee < 0.0) {
        throw core::ValidationException(
            "Фиксированный сбор не может быть отрицательным",
            core::ErrorCode::ValueOutOfRange, "CommuterTrain::flatFee");
    }
    this->flatFee = flatFee;
}

TrainKind CommuterTrain::kind() const noexcept { return TrainKind::Commuter; }

void CommuterTrain::printTableHeader(std::ostream& os) const {
    PassengerTrain::printTableHeader(os);
    core::io::printCell(os, "Фикс.сбор", 10);
}

std::istream& operator>>(std::istream& is, CommuterTrain& t) {
    is >> static_cast<PassengerTrain&>(t);
    t.setFlatFee(core::io::inputDouble(
        is, "Введите фиксированный сбор: ", "CommuterTrain::flatFee"));
    return is;
}

std::ostream& operator<<(std::ostream& os, const CommuterTrain& t) {
    os << static_cast<const PassengerTrain&>(t);
    core::io::printCell(os, core::io::formatDouble(t.flatFee, 2), 10);
    return os;
}

void CommuterTrain::writeText(std::ostream& os) const {
    PassengerTrain::writeText(os);
    os << ' ' << flatFee;
}

void CommuterTrain::readText(std::istream& is) {
    PassengerTrain::readText(is);
    setFlatFee(core::io::inputDouble(is, "", "CommuterTrain::flatFee"));
}

void CommuterTrain::writeBinary(std::ostream& os) const {
    PassengerTrain::writeBinary(os);
    core::io::writeRaw(os, flatFee);
}

void CommuterTrain::readBinary(std::istream& is) {
    PassengerTrain::readBinary(is);
    const double fee = core::io::readRaw<double>(is);
    if (!is) {
        throw core::ValidationException(
            "Ошибка чтения данных: файл повреждён или закончился",
            core::ErrorCode::ValidationError, "CommuterTrain::readBinary");
    }
    setFlatFee(fee);
}

} // namespace domain