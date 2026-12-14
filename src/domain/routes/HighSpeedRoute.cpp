// src/domain/routes/HighSpeedRoute.cpp
#include "domain/routes/HighSpeedRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

HighSpeedRoute::HighSpeedRoute() : LongDistanceRoute(), speedMultiplier(1.0) {}

// [не используется] HighSpeedRoute::HighSpeedRoute(int id, const std::string& trainName, double speed,
//                                const std::vector<Station*>& stations,
//                                const std::string& departureDate, const std::string& departureTime,
//                                double ticketPrice, bool seatAccounting, int totalSeats,
//                                ComfortClass comfortClass, int carriageCount, double speedMultiplier)
//     : LongDistanceRoute(id, trainName, speed, stations, departureDate, departureTime,
//                        ticketPrice, seatAccounting, totalSeats, comfortClass, carriageCount),
//       speedMultiplier(1.0) {
//     setSpeedMultiplier(speedMultiplier);
// }

// [не используется] double HighSpeedRoute::getSpeedMultiplier() const noexcept { return speedMultiplier; }

void HighSpeedRoute::setSpeedMultiplier(double speedMultiplier) {
    if (speedMultiplier < 1.0) {
        throw core::ValidationException("Коэффициент скорости должен быть не меньше 1",
                                        core::ErrorCode::ValueOutOfRange, "HighSpeedRoute::speedMultiplier");
    }
    this->speedMultiplier = speedMultiplier;
}

RouteKind HighSpeedRoute::kind() const noexcept { return RouteKind::HighSpeed; }

void HighSpeedRoute::printTableHeader(std::ostream& os) const {
    LongDistanceRoute::printTableHeader(os);
    core::io::printCell(os, "Коэф.", 6);
}

void HighSpeedRoute::edit(const StationFinder& findStation) {
    std::cout << "Что изменить:\n1. Поля рейса дальнего следования\n2. Коэффициент скорости\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "HighSpeedRoute::edit", 0, 2)) {
        case 1: LongDistanceRoute::edit(findStation); break;
        case 2: setSpeedMultiplier(core::io::inputDouble(std::cin, "Коэффициент скорости (новое значение): ", "HighSpeedRoute::speedMultiplier", 1.0)); break;
        default: break;
    }
}

void HighSpeedRoute::writeText(std::ostream& os) const {
    LongDistanceRoute::writeText(os);
    os << '\n' << speedMultiplier;
}

void HighSpeedRoute::readText(std::istream& is) {
    LongDistanceRoute::readText(is);
    setSpeedMultiplier(core::io::inputDouble(is, "", "HighSpeedRoute::speedMultiplier", 1.0));
}

std::ostream& operator<<(std::ostream& os, const HighSpeedRoute& r) {
    os << static_cast<const LongDistanceRoute&>(r);
    core::io::printCell(os, core::io::formatDouble(r.speedMultiplier, 2), 6);
    return os;
}

std::istream& operator>>(std::istream& is, HighSpeedRoute& r) {
    is >> static_cast<LongDistanceRoute&>(r);
    r.setSpeedMultiplier(core::io::inputDouble(is, "Коэффициент скорости: ", "HighSpeedRoute::speedMultiplier", 1.0));
    return is;
}

} // namespace domain
