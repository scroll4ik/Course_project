// src/domain/trains/HeavyCargoTrain.cpp
#include "domain/trains/HeavyCargoTrain.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"
#include "core/io/Format.hpp"

namespace domain {

HeavyCargoTrain::HeavyCargoTrain() : FreightTrain(), maxParcelWeightKg(0.0) {}

HeavyCargoTrain::HeavyCargoTrain(int id, const std::string& name, double speed,
                                 double maxLoadKg, double basePricePerKg,
                                 double maxParcelWeightKg)
    : FreightTrain(id, name, speed, maxLoadKg, basePricePerKg), maxParcelWeightKg(0.0) {
    setMaxParcelWeightKg(maxParcelWeightKg);
}

double HeavyCargoTrain::getMaxParcelWeightKg() const noexcept { return maxParcelWeightKg; }

void HeavyCargoTrain::setMaxParcelWeightKg(double maxParcelWeightKg) {
    if (maxParcelWeightKg <= 0.0) {
        throw core::ValidationException(
            "Максимальный вес единицы груза должен быть больше нуля",
            core::ErrorCode::NonPositiveValue, "HeavyCargoTrain::maxParcelWeightKg");
    }
    this->maxParcelWeightKg = maxParcelWeightKg;
}

TrainKind HeavyCargoTrain::kind() const noexcept { return TrainKind::HeavyCargo; }

void HeavyCargoTrain::printTableHeader(std::ostream& os) const {
    FreightTrain::printTableHeader(os);
    core::io::printCell(os, "Макс.место(кг)", 15);
}

std::istream& operator>>(std::istream& is, HeavyCargoTrain& t) {
    is >> static_cast<FreightTrain&>(t);
    t.setMaxParcelWeightKg(core::io::inputDouble(
        is, "Введите макс. вес единицы груза (кг): ", "HeavyCargoTrain::maxParcelWeightKg"));
    return is;
}

std::ostream& operator<<(std::ostream& os, const HeavyCargoTrain& t) {
    os << static_cast<const FreightTrain&>(t);
    core::io::printCell(os, core::io::formatDouble(t.maxParcelWeightKg, 1), 15);
    return os;
}

void HeavyCargoTrain::writeText(std::ostream& os) const {
    FreightTrain::writeText(os);
    os << ' ' << maxParcelWeightKg;
}

void HeavyCargoTrain::readText(std::istream& is) {
    FreightTrain::readText(is);
    setMaxParcelWeightKg(core::io::inputDouble(is, "", "HeavyCargoTrain::maxParcelWeightKg"));
}


// ---------------------------------------------------------------- edit

void HeavyCargoTrain::edit() {
    std::cout << "Что изменить:\n1. Поля грузового поезда\n2. Макс. вес единицы груза (кг)\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "HeavyCargoTrain::edit", 0, 2)) {
        case 1: FreightTrain::edit(); break;
        case 2: setMaxParcelWeightKg(core::io::inputDouble(std::cin, "Новый макс. вес единицы груза (кг): ", "HeavyCargoTrain::maxParcelWeightKg")); break;
        default: break;
    }
}

} // namespace domain