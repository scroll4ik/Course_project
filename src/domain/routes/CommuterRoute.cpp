// src/domain/routes/CommuterRoute.cpp
#include "domain/routes/CommuterRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

CommuterRoute::CommuterRoute() : Route(), flatFee(0.0) {}

// [не используется] CommuterRoute::CommuterRoute(int id, const std::string& trainName, double speed,
//                              const std::vector<Station*>& stations,
//                              const std::string& departureDate, const std::string& departureTime,
//                              double ticketPrice, bool seatAccounting, int totalSeats,
//                              double flatFee)
//     : Route(id, trainName, speed, stations, departureDate, departureTime,
//            ticketPrice, seatAccounting, totalSeats),
//       flatFee(0.0) {
//     setFlatFee(flatFee);
// }

// [не используется] double CommuterRoute::getFlatFee() const noexcept { return flatFee; }

void CommuterRoute::setFlatFee(double flatFee) {
    if (flatFee < 0.0) {
        throw core::ValidationException("Сбор не может быть отрицательным",
                                        core::ErrorCode::ValueOutOfRange, "CommuterRoute::flatFee");
    }
    this->flatFee = flatFee;
}

RouteKind CommuterRoute::kind() const noexcept { return RouteKind::Commuter; }

void CommuterRoute::printTableHeader(std::ostream& os) const {
    Route::printTableHeader(os);
    core::io::printCell(os, "Сбор", 8);
}

void CommuterRoute::edit(const StationFinder& findStation) {
    std::cout << "Что изменить:\n1. Поля рейса\n2. Фиксированный сбор\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "CommuterRoute::edit", 0, 2)) {
        case 1: Route::edit(findStation); break;
        case 2: setFlatFee(core::io::inputDouble(std::cin, "Фиксированный сбор (новое значение): ", "CommuterRoute::flatFee", 0.0)); break;
        default: break;
    }
}

void CommuterRoute::writeText(std::ostream& os) const {
    Route::writeText(os);
    os << '\n' << flatFee;
}

void CommuterRoute::readText(std::istream& is) {
    Route::readText(is);
    setFlatFee(core::io::inputDouble(is, "", "CommuterRoute::flatFee", 0.0));
}

std::ostream& operator<<(std::ostream& os, const CommuterRoute& r) {
    os << static_cast<const Route&>(r);
    core::io::printCell(os, core::io::formatDouble(r.flatFee, 2), 8);
    return os;
}

std::istream& operator>>(std::istream& is, CommuterRoute& r) {
    is >> static_cast<Route&>(r);
    r.setFlatFee(core::io::inputDouble(is, "Фиксированный сбор: ", "CommuterRoute::flatFee", 0.0));
    return is;
}

} // namespace domain
