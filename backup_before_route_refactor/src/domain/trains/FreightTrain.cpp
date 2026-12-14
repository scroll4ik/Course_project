// src/domain/trains/FreightTrain.cpp
#include "domain/trains/FreightTrain.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"
#include "core/io/Format.hpp"
namespace domain {

FreightTrain::FreightTrain() : Train(), maxLoadKg(0.0), basePricePerKg(0.0) {}

FreightTrain::FreightTrain(int id, const std::string& name, double speed,
                           double maxLoadKg, double basePricePerKg)
    : Train(id, name, speed), maxLoadKg(0.0), basePricePerKg(0.0) {
    setMaxLoadKg(maxLoadKg);
    setBasePricePerKg(basePricePerKg);
}

double FreightTrain::getMaxLoadKg() const noexcept { return maxLoadKg; }
double FreightTrain::getBasePricePerKg() const noexcept { return basePricePerKg; }

void FreightTrain::setMaxLoadKg(double maxLoadKg) {
    if (maxLoadKg <= 0.0) {
        throw core::ValidationException(
            "Максимальная загрузка (кг) должна быть больше нуля",
            core::ErrorCode::NonPositiveValue, "FreightTrain::maxLoadKg");
    }
    this->maxLoadKg = maxLoadKg;
}

void FreightTrain::setBasePricePerKg(double basePricePerKg) {
    if (basePricePerKg <= 0.0) {
        throw core::ValidationException(
            "Цена за кг должна быть больше нуля",
            core::ErrorCode::NonPositiveValue, "FreightTrain::basePricePerKg");
    }
    this->basePricePerKg = basePricePerKg;
}

TrainKind FreightTrain::kind() const noexcept { return TrainKind::Freight; }

void FreightTrain::printTableHeader(std::ostream& os) const {
    Train::printTableHeader(os);
    core::io::printCell(os, "Макс.груз(кг)", 14);
    core::io::printCell(os, "Цена/кг", 9);
}

std::istream& operator>>(std::istream& is, FreightTrain& t) {
    is >> static_cast<Train&>(t);
    t.setMaxLoadKg(core::io::inputDouble(
        is, "Введите макс. загрузку (кг): ", "FreightTrain::maxLoadKg"));
    t.setBasePricePerKg(core::io::inputDouble(
        is, "Введите базовую цену за кг: ", "FreightTrain::basePricePerKg"));
    return is;
}

std::ostream& operator<<(std::ostream& os, const FreightTrain& t) {
    os << static_cast<const Train&>(t);
    core::io::printCell(os, core::io::formatDouble(t.maxLoadKg, 1), 14);
    core::io::printCell(os, core::io::formatDouble(t.basePricePerKg, 2), 9);
    return os;
}

void FreightTrain::writeText(std::ostream& os) const {
    Train::writeText(os);
    os << ' ' << maxLoadKg << ' ' << basePricePerKg;
}

void FreightTrain::readText(std::istream& is) {
    Train::readText(is);
    setMaxLoadKg(core::io::inputDouble(is, "", "FreightTrain::maxLoadKg"));
    setBasePricePerKg(core::io::inputDouble(is, "", "FreightTrain::basePricePerKg"));
}



// ---------------------------------------------------------------- edit

void FreightTrain::edit() {
    std::cout << "Что изменить:\n1. Общие поля поезда\n2. Макс. загрузку (кг)\n3. Цену за кг\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "FreightTrain::edit", 0, 3)) {
        case 1: Train::edit(); break;
        case 2: setMaxLoadKg(core::io::inputDouble(std::cin, "Новая макс. загрузка (кг): ", "FreightTrain::maxLoadKg")); break;
        case 3: setBasePricePerKg(core::io::inputDouble(std::cin, "Новая цена за кг: ", "FreightTrain::basePricePerKg")); break;
        default: break;
    }
}

} // namespace domain