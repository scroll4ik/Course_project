// src/domain/routes/NightRoute.cpp
#include "domain/routes/NightRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

NightRoute::NightRoute() : LongDistanceRoute(), bedLinenFee(0.0) {}

// [не используется] NightRoute::NightRoute(int id, const std::string& trainName, double speed,
//                        const std::vector<Station*>& stations,
//                        const std::string& departureDate, const std::string& departureTime,
//                        double ticketPrice, bool seatAccounting, int totalSeats,
//                        ComfortClass comfortClass, int carriageCount, double bedLinenFee)
//     : LongDistanceRoute(id, trainName, speed, stations, departureDate, departureTime,
//                        ticketPrice, seatAccounting, totalSeats, comfortClass, carriageCount),
//       bedLinenFee(0.0) {
//     setBedLinenFee(bedLinenFee);
// }

// [не используется] double NightRoute::getBedLinenFee() const noexcept { return bedLinenFee; }

void NightRoute::setBedLinenFee(double bedLinenFee) {
    if (bedLinenFee < 0.0) {
        throw core::ValidationException("Плата за бельё не может быть отрицательной",
                                        core::ErrorCode::ValueOutOfRange, "NightRoute::bedLinenFee");
    }
    this->bedLinenFee = bedLinenFee;
}

RouteKind NightRoute::kind() const noexcept { return RouteKind::Night; }

void NightRoute::printTableHeader(std::ostream& os) const {
    LongDistanceRoute::printTableHeader(os);
    core::io::printCell(os, "Бельё", 8);
}

void NightRoute::edit(const StationFinder& findStation) {
    std::cout << "Что изменить:\n1. Поля рейса дальнего следования\n2. Плата за бельё\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "NightRoute::edit", 0, 2)) {
        case 1: LongDistanceRoute::edit(findStation); break;
        case 2: setBedLinenFee(core::io::inputDouble(std::cin, "Плата за бельё (новое значение): ", "NightRoute::bedLinenFee", 0.0)); break;
        default: break;
    }
}

void NightRoute::writeText(std::ostream& os) const {
    LongDistanceRoute::writeText(os);
    os << '\n' << bedLinenFee;
}

void NightRoute::readText(std::istream& is) {
    LongDistanceRoute::readText(is);
    setBedLinenFee(core::io::inputDouble(is, "", "NightRoute::bedLinenFee", 0.0));
}

std::ostream& operator<<(std::ostream& os, const NightRoute& r) {
    os << static_cast<const LongDistanceRoute&>(r);
    core::io::printCell(os, core::io::formatDouble(r.bedLinenFee, 2), 8);
    return os;
}

std::istream& operator>>(std::istream& is, NightRoute& r) {
    is >> static_cast<LongDistanceRoute&>(r);
    r.setBedLinenFee(core::io::inputDouble(is, "Плата за бельё: ", "NightRoute::bedLinenFee", 0.0));
    return is;
}

} // namespace domain
