// src/domain/trains/PostalTrain.cpp
#include "domain/trains/PostalTrain.hpp"

#include <cstdint>

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"
#include "core/io/Format.hpp"

namespace domain {

PostalTrain::PostalTrain()
    : FreightTrain(), maxParcelWeightKg(0.0), supportsFragile(false) {}

PostalTrain::PostalTrain(int id, const std::string& name, double speed,
                         double maxLoadKg, double basePricePerKg,
                         double maxParcelWeightKg, bool supportsFragile)
    : FreightTrain(id, name, speed, maxLoadKg, basePricePerKg),
      maxParcelWeightKg(0.0), supportsFragile(supportsFragile) {
    setMaxParcelWeightKg(maxParcelWeightKg);
}

double PostalTrain::getMaxParcelWeightKg() const noexcept { return maxParcelWeightKg; }
bool PostalTrain::getSupportsFragile() const noexcept { return supportsFragile; }

void PostalTrain::setMaxParcelWeightKg(double maxParcelWeightKg) {
    if (maxParcelWeightKg <= 0.0) {
        throw core::ValidationException(
            "Максимальный вес посылки должен быть больше нуля",
            core::ErrorCode::NonPositiveValue, "PostalTrain::maxParcelWeightKg");
    }
    this->maxParcelWeightKg = maxParcelWeightKg;
}

void PostalTrain::setSupportsFragile(bool supportsFragile) noexcept {
    this->supportsFragile = supportsFragile;
}

TrainKind PostalTrain::kind() const noexcept { return TrainKind::Postal; }

void PostalTrain::printTableHeader(std::ostream& os) const {
    FreightTrain::printTableHeader(os);
    core::io::printCell(os, "Посылка(кг)", 12);
    core::io::printCell(os, "Хрупкое", 8);
}

std::istream& operator>>(std::istream& is, PostalTrain& t) {
    is >> static_cast<FreightTrain&>(t);
    t.setMaxParcelWeightKg(core::io::inputDouble(
        is, "Введите макс. вес посылки (кг): ", "PostalTrain::maxParcelWeightKg"));
    t.setSupportsFragile(core::io::inputBool(
        is, "Хрупкие грузы (1 - да, 0 - нет): ", "PostalTrain::supportsFragile"));
    return is;
}

std::ostream& operator<<(std::ostream& os, const PostalTrain& t) {
    os << static_cast<const FreightTrain&>(t);
    core::io::printCell(os, core::io::formatDouble(t.maxParcelWeightKg, 1), 12);
    core::io::printCell(os, t.supportsFragile ? "Да" : "Нет", 8);
    return os;
}

void PostalTrain::writeText(std::ostream& os) const {
    FreightTrain::writeText(os);
    os << ' ' << maxParcelWeightKg << ' ' << (supportsFragile ? 1 : 0);
}

void PostalTrain::readText(std::istream& is) {
    FreightTrain::readText(is);
    setMaxParcelWeightKg(core::io::inputDouble(is, "", "PostalTrain::maxParcelWeightKg"));
    setSupportsFragile(core::io::inputBool(is, "", "PostalTrain::supportsFragile"));
}


// ---------------------------------------------------------------- edit

void PostalTrain::edit() {
    std::cout << "Что изменить:\n1. Поля грузового поезда\n2. Макс. вес посылки (кг)\n3. Хрупкие грузы\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "PostalTrain::edit", 0, 3)) {
        case 1: FreightTrain::edit(); break;
        case 2: setMaxParcelWeightKg(core::io::inputDouble(std::cin, "Новый макс. вес посылки (кг): ", "PostalTrain::maxParcelWeightKg")); break;
        case 3: setSupportsFragile(core::io::inputBool(std::cin, "Хрупкие грузы (1 - да, 0 - нет): ", "PostalTrain::supportsFragile")); break;
        default: break;
    }
}

} // namespace domain