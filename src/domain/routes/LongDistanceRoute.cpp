// src/domain/routes/LongDistanceRoute.cpp
#include "domain/routes/LongDistanceRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

using core::io::Align;

LongDistanceRoute::LongDistanceRoute() : Route(), comfortClass(ComfortClass::Placart), carriageCount(1) {}

void LongDistanceRoute::setComfortClass(ComfortClass comfortClass) {
    this->comfortClass = comfortClass;
}

void LongDistanceRoute::setCarriageCount(int carriageCount) {
    if (carriageCount <= 0) {
        throw core::ValidationException("Количество вагонов должно быть больше нуля",
                                        core::ErrorCode::NonPositiveValue, "LongDistanceRoute::carriageCount");
    }
    this->carriageCount = carriageCount;
}

RouteKind LongDistanceRoute::kind() const noexcept { return RouteKind::LongDistance; }

double LongDistanceRoute::comfortFactor() const noexcept {
    static const double rate[] = {1.0, 1.0, 1.5, 2.5};  // индекс - ComfortClass: плацкарт, купе, люкс
    return rate[static_cast<int>(comfortClass)];
}

void LongDistanceRoute::printTableHeader(std::ostream& os) const {
    Route::printTableHeader(os);
    core::io::printCell(os, "Комфорт", 8);
    core::io::printCell(os, "Вагоны", 6, Align::Right);
}

void LongDistanceRoute::printTableRow(std::ostream& os) const {
    Route::printTableRow(os);
    core::io::printCell(os, comfortClassToString(comfortClass), 8);
    core::io::printCell(os, std::to_string(carriageCount), 6, Align::Right);
}

void LongDistanceRoute::edit() {
    std::cout << "Что изменить:\n1. Поля рейса\n2. Класс комфорта\n3. Количество вагонов\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "LongDistanceRoute::edit", 0, 3)) {
        case 1: Route::edit(); break;
        case 2: setComfortClass(comfortClassFromInt(core::io::inputInt(std::cin, "Класс комфорта (1-Плацкарт, 2-Купе, 3-Люкс) (новое значение): ", "LongDistanceRoute::comfortClass", 1, 3))); break;
        case 3: setCarriageCount(core::io::inputInt(std::cin, "Количество вагонов (новое значение): ", "LongDistanceRoute::carriageCount", 1)); break;
        default: break;
    }
}



std::ostream& operator<<(std::ostream& os, const LongDistanceRoute& r) {
    r.printTableRow(os);
    return os;
}

std::istream& operator>>(std::istream& is, LongDistanceRoute& r) {
    is >> static_cast<Route&>(r);
    r.setComfortClass(comfortClassFromInt(core::io::inputInt(is, "Класс комфорта (1-Плацкарт, 2-Купе, 3-Люкс): ", "LongDistanceRoute::comfortClass", 1, 3)));
    r.setCarriageCount(core::io::inputInt(is, "Количество вагонов: ", "LongDistanceRoute::carriageCount", 1));
    return is;
}

void LongDistanceRoute::writeExtra(std::ostream& os) const {
    Route::writeExtra(os);
    os << core::io::kColumnSep << static_cast<int>(comfortClass) << core::io::kColumnSep << carriageCount;
}

void LongDistanceRoute::readExtra(core::io::RowReader& row) {
    Route::readExtra(row);
    setComfortClass(comfortClassFromInt(row.nextInt("LongDistanceRoute::comfortClass", 1, 3)));
    setCarriageCount(row.nextInt("LongDistanceRoute::carriageCount", 1));
}

} // namespace domain
