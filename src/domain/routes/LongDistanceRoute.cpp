// src/domain/routes/LongDistanceRoute.cpp
#include "domain/routes/LongDistanceRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

LongDistanceRoute::LongDistanceRoute() : Route(), comfortClass(ComfortClass::Placart), carriageCount(1) {}

// [не используется] LongDistanceRoute::LongDistanceRoute(int id, const std::string& trainName, double speed,
//                                      const std::vector<Station*>& stations,
//                                      const std::string& departureDate, const std::string& departureTime,
//                                      double ticketPrice, bool seatAccounting, int totalSeats,
//                                      ComfortClass comfortClass, int carriageCount)
//     : Route(id, trainName, speed, stations, departureDate, departureTime,
//            ticketPrice, seatAccounting, totalSeats),
//       comfortClass(ComfortClass::Placart), carriageCount(1) {
//     setComfortClass(comfortClass);
//     setCarriageCount(carriageCount);
// }

// [не используется] ComfortClass LongDistanceRoute::getComfortClass() const noexcept { return comfortClass; }
// [не используется] int LongDistanceRoute::getCarriageCount() const noexcept { return carriageCount; }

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

void LongDistanceRoute::printTableHeader(std::ostream& os) const {
    Route::printTableHeader(os);
    core::io::printCell(os, "Комфорт", 10);
    core::io::printCell(os, "Вагоны", 7);
}

void LongDistanceRoute::edit(const StationFinder& findStation) {
    std::cout << "Что изменить:\n1. Поля рейса\n2. Класс комфорта\n3. Количество вагонов\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "LongDistanceRoute::edit", 0, 3)) {
        case 1: Route::edit(findStation); break;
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
