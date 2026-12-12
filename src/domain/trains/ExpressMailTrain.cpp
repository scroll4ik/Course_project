// src/domain/trains/ExpressMailTrain.cpp
#include "domain/trains/ExpressMailTrain.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"
#include "core/io/Format.hpp"

namespace domain {

ExpressMailTrain::ExpressMailTrain() : PostalTrain(), urgencyMultiplier(1.0) {}

ExpressMailTrain::ExpressMailTrain(int id, const std::string& name, double speed,
                                   double maxLoadKg, double basePricePerKg,
                                   double maxParcelWeightKg, bool supportsFragile,
                                   double urgencyMultiplier)
    : PostalTrain(id, name, speed, maxLoadKg, basePricePerKg,
                  maxParcelWeightKg, supportsFragile),
      urgencyMultiplier(1.0) {
    setUrgencyMultiplier(urgencyMultiplier);
}

double ExpressMailTrain::getUrgencyMultiplier() const noexcept { return urgencyMultiplier; }

void ExpressMailTrain::setUrgencyMultiplier(double urgencyMultiplier) {
    if (urgencyMultiplier <= 0.0) {
        throw core::ValidationException(
            "Коэффициент срочности должен быть больше нуля",
            core::ErrorCode::NonPositiveValue, "ExpressMailTrain::urgencyMultiplier");
    }
    this->urgencyMultiplier = urgencyMultiplier;
}

TrainKind ExpressMailTrain::kind() const noexcept { return TrainKind::ExpressMail; }

void ExpressMailTrain::printTableHeader(std::ostream& os) const {
    PostalTrain::printTableHeader(os);
    core::io::printCell(os, "Срочность", 10);
}

std::istream& operator>>(std::istream& is, ExpressMailTrain& t) {
    is >> static_cast<PostalTrain&>(t);
    t.setUrgencyMultiplier(core::io::inputDouble(
        is, "Введите коэффициент срочности: ", "ExpressMailTrain::urgencyMultiplier"));
    return is;
}

std::ostream& operator<<(std::ostream& os, const ExpressMailTrain& t) {
    os << static_cast<const PostalTrain&>(t);
    core::io::printCell(os, core::io::formatDouble(t.urgencyMultiplier, 2), 10);
    return os;
}

void ExpressMailTrain::writeText(std::ostream& os) const {
    PostalTrain::writeText(os);
    os << ' ' << urgencyMultiplier;
}

void ExpressMailTrain::readText(std::istream& is) {
    PostalTrain::readText(is);
    setUrgencyMultiplier(core::io::inputDouble(is, "", "ExpressMailTrain::urgencyMultiplier"));
}

void ExpressMailTrain::writeBinary(std::ostream& os) const {
    PostalTrain::writeBinary(os);
    core::io::writeRaw(os, urgencyMultiplier);
}

void ExpressMailTrain::readBinary(std::istream& is) {
    PostalTrain::readBinary(is);
    const double value = core::io::readRaw<double>(is);
    if (!is) {
        throw core::ValidationException(
            "Ошибка чтения данных: файл повреждён или закончился",
            core::ErrorCode::ValidationError, "ExpressMailTrain::readBinary");
    }
    setUrgencyMultiplier(value);
}

} // namespace domain   