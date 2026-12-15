// src/domain/routes/LongDistanceRoute.cpp
#include "domain/routes/LongDistanceRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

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

double LongDistanceRoute::priceBetween(const std::string& from, const std::string& to) const {
    static const double comfortRate[] = {0.0, 1.0, 1.5, 2.5};  // индекс - ComfortClass: плацкарт, купе, люкс
    return Route::priceBetween(from, to) * comfortRate[static_cast<int>(comfortClass)];
}

void LongDistanceRoute::printTableHeader(std::ostream& os) const {
    Route::printTableHeader(os);
    core::io::printCell(os, "Комфорт", 10);
    core::io::printCell(os, "Вагоны", 7);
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

void LongDistanceRoute::writeText(std::ostream& os) const {
    Route::writeText(os);
    os << '\n' << static_cast<int>(comfortClass) << ' ' << carriageCount;
}

void LongDistanceRoute::readText(std::istream& is) {
    Route::readText(is);
    setComfortClass(comfortClassFromInt(core::io::inputInt(is, "", "LongDistanceRoute::comfortClass", 1, 3)));
    setCarriageCount(core::io::inputInt(is, "", "LongDistanceRoute::carriageCount", 1));
}

std::ostream& operator<<(std::ostream& os, const LongDistanceRoute& r) {
    os << static_cast<const Route&>(r);
    core::io::printCell(os, comfortClassToString(r.comfortClass), 10);
    core::io::printCell(os, std::to_string(r.carriageCount), 7);
    return os;
}

std::istream& operator>>(std::istream& is, LongDistanceRoute& r) {
    is >> static_cast<Route&>(r);
    r.setComfortClass(comfortClassFromInt(core::io::inputInt(is, "Класс комфорта (1-Плацкарт, 2-Купе, 3-Люкс): ", "LongDistanceRoute::comfortClass", 1, 3)));
    r.setCarriageCount(core::io::inputInt(is, "Количество вагонов: ", "LongDistanceRoute::carriageCount", 1));
    return is;
}

} // namespace domain
