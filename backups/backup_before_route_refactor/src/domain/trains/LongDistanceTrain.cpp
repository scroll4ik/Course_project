// src/domain/trains/LongDistanceTrain.cpp
#include "domain/trains/LongDistanceTrain.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"
#include "core/io/Format.hpp"

namespace domain {

LongDistanceTrain::LongDistanceTrain()
    : PassengerTrain(), comfortClass(ComfortClass::Placart), carriageCount(1) {}

LongDistanceTrain::LongDistanceTrain(int id, const std::string& name, double speed,
                                     int totalSeats, double basePricePerKm,
                                     ComfortClass comfortClass, int carriageCount)
    : PassengerTrain(id, name, speed, totalSeats, basePricePerKm),
      comfortClass(comfortClass), carriageCount(1) {
    setCarriageCount(carriageCount);
}

ComfortClass LongDistanceTrain::getComfortClass() const noexcept { return comfortClass; }
int LongDistanceTrain::getCarriageCount() const noexcept { return carriageCount; }

void LongDistanceTrain::setComfortClass(ComfortClass comfortClass) noexcept {
    this->comfortClass = comfortClass;
}

void LongDistanceTrain::setCarriageCount(int carriageCount) {
    if (carriageCount <= 0) {
        throw core::ValidationException(
            "Количество вагонов должно быть больше нуля",
            core::ErrorCode::NonPositiveValue, "LongDistanceTrain::carriageCount");
    }
    this->carriageCount = carriageCount;
}

TrainKind LongDistanceTrain::kind() const noexcept { return TrainKind::LongDistance; }

void LongDistanceTrain::printTableHeader(std::ostream& os) const {
    PassengerTrain::printTableHeader(os);
    core::io::printCell(os, "Комфорт", 10);
    core::io::printCell(os, "Вагоны", 7);
}

std::istream& operator>>(std::istream& is, LongDistanceTrain& t) {
    is >> static_cast<PassengerTrain&>(t);
    const int cls = core::io::inputInt(
        is, "Введите класс комфорта (1-Плацкарт, 2-Купе, 3-Люкс): ",
        "LongDistanceTrain::comfortClass", 1, 3);
    t.setComfortClass(comfortClassFromInt(cls));
    t.setCarriageCount(core::io::inputInt(
        is, "Введите количество вагонов: ", "LongDistanceTrain::carriageCount"));
    return is;
}

std::ostream& operator<<(std::ostream& os, const LongDistanceTrain& t) {
    os << static_cast<const PassengerTrain&>(t);
    core::io::printCell(os, comfortClassToString(t.comfortClass), 10);
    core::io::printCell(os, std::to_string(t.carriageCount), 7);
    return os;
}

void LongDistanceTrain::writeText(std::ostream& os) const {
    PassengerTrain::writeText(os);
    os << ' ' << static_cast<int>(comfortClass) << ' ' << carriageCount;
}

void LongDistanceTrain::readText(std::istream& is) {
    PassengerTrain::readText(is);
    setComfortClass(comfortClassFromInt(
        core::io::inputInt(is, "", "LongDistanceTrain::comfortClass")));
    setCarriageCount(core::io::inputInt(is, "", "LongDistanceTrain::carriageCount"));
}


// ---------------------------------------------------------------- edit

void LongDistanceTrain::edit() {
    std::cout << "Что изменить:\n1. Поля пассажирского поезда\n2. Класс комфорта\n3. Количество вагонов\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "LongDistanceTrain::edit", 0, 3)) {
        case 1: PassengerTrain::edit(); break;
        case 2:
            setComfortClass(comfortClassFromInt(core::io::inputInt(
                std::cin, "Класс комфорта (1-Плацкарт, 2-Купе, 3-Люкс): ",
                "LongDistanceTrain::comfortClass", 1, 3)));
            break;
        case 3: setCarriageCount(core::io::inputInt(std::cin, "Новое количество вагонов: ", "LongDistanceTrain::carriageCount")); break;
        default: break;
    }
}

} // namespace domain