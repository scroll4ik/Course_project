// src/domain/trains/HighSpeedTrain.cpp
#include "domain/trains/HighSpeedTrain.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"
#include "core/io/Format.hpp"

namespace domain {

HighSpeedTrain::HighSpeedTrain() : LongDistanceTrain(), speedMultiplier(1.0) {}

HighSpeedTrain::HighSpeedTrain(int id, const std::string& name, double speed,
                               int totalSeats, double basePricePerKm,
                               ComfortClass comfortClass, int carriageCount,
                               double speedMultiplier)
    : LongDistanceTrain(id, name, speed, totalSeats, basePricePerKm,
                        comfortClass, carriageCount),
      speedMultiplier(1.0) {
    setSpeedMultiplier(speedMultiplier);
}

double HighSpeedTrain::getSpeedMultiplier() const noexcept { return speedMultiplier; }

void HighSpeedTrain::setSpeedMultiplier(double speedMultiplier) {
    if (speedMultiplier <= 0.0) {
        throw core::ValidationException(
            "Множитель скорости должен быть больше нуля",
            core::ErrorCode::NonPositiveValue, "HighSpeedTrain::speedMultiplier");
    }
    this->speedMultiplier = speedMultiplier;
}

TrainKind HighSpeedTrain::kind() const noexcept { return TrainKind::HighSpeed; }

void HighSpeedTrain::printTableHeader(std::ostream& os) const {
    LongDistanceTrain::printTableHeader(os);
    core::io::printCell(os, "Множ.скор.", 11);
}

std::istream& operator>>(std::istream& is, HighSpeedTrain& t) {
    is >> static_cast<LongDistanceTrain&>(t);
    t.setSpeedMultiplier(core::io::inputDouble(
        is, "Введите множитель скорости: ", "HighSpeedTrain::speedMultiplier"));
    return is;
}

std::ostream& operator<<(std::ostream& os, const HighSpeedTrain& t) {
    os << static_cast<const LongDistanceTrain&>(t);
    core::io::printCell(os, core::io::formatDouble(t.speedMultiplier, 2), 11);
    return os;
}

void HighSpeedTrain::writeText(std::ostream& os) const {
    LongDistanceTrain::writeText(os);
    os << ' ' << speedMultiplier;
}

void HighSpeedTrain::readText(std::istream& is) {
    LongDistanceTrain::readText(is);
    setSpeedMultiplier(core::io::inputDouble(is, "", "HighSpeedTrain::speedMultiplier"));
}

void HighSpeedTrain::writeBinary(std::ostream& os) const {
    LongDistanceTrain::writeBinary(os);
    core::io::writeRaw(os, speedMultiplier);
}

void HighSpeedTrain::readBinary(std::istream& is) {
    LongDistanceTrain::readBinary(is);
    const double value = core::io::readRaw<double>(is);
    if (!is) {
        throw core::ValidationException(
            "Ошибка чтения данных: файл повреждён или закончился",
            core::ErrorCode::ValidationError, "HighSpeedTrain::readBinary");
    }
    setSpeedMultiplier(value);
}

} // namespace domain