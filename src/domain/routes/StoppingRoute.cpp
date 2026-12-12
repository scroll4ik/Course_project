// src/domain/routes/StoppingRoute.cpp
#include "domain/routes/StoppingRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

StoppingRoute::StoppingRoute() : Route(), stopDurationMinutes(0) {}

StoppingRoute::StoppingRoute(int id, Train* train,
                             const std::string& origin, const std::string& destination,
                             const std::string& departureDate, const std::string& departureTime,
                             double ticketPrice, bool seatAccounting, int totalSeats,
                             int stopDurationMinutes)
    : Route(id, train, origin, destination, departureDate, departureTime,
            ticketPrice, seatAccounting, totalSeats),
      stopDurationMinutes(0) {
    setStopDurationMinutes(stopDurationMinutes);
}

int StoppingRoute::getStopDurationMinutes() const noexcept { return stopDurationMinutes; }

void StoppingRoute::setStopDurationMinutes(int stopDurationMinutes) {
    if (stopDurationMinutes < 0) {
        throw core::ValidationException("Длительность стоянки не может быть отрицательной",
                                        core::ErrorCode::ValueOutOfRange,
                                        "StoppingRoute::stopDurationMinutes");
    }
    this->stopDurationMinutes = stopDurationMinutes;
}

RouteKind StoppingRoute::kind() const noexcept { return RouteKind::Stopping; }

void StoppingRoute::printTableHeader(std::ostream& os) const {
    Route::printTableHeader(os);
    core::io::printCell(os, "Стоянка(мин)", 13);
}

std::istream& operator>>(std::istream& is, StoppingRoute& r) {
    is >> static_cast<Route&>(r);
    r.setStopDurationMinutes(core::io::inputInt(
        is, "Длительность стоянки на станции (мин): ", "StoppingRoute::stopDurationMinutes"));
    return is;
}

std::ostream& operator<<(std::ostream& os, const StoppingRoute& r) {
    os << static_cast<const Route&>(r);
    core::io::printCell(os, std::to_string(r.stopDurationMinutes), 13);
    return os;
}

void StoppingRoute::writeText(std::ostream& os) const {
    Route::writeText(os);
    os << '\n' << stopDurationMinutes;
}

void StoppingRoute::readText(std::istream& is) {
    Route::readText(is);
    setStopDurationMinutes(core::io::inputInt(is, "", "StoppingRoute::stopDurationMinutes"));
}

void StoppingRoute::writeBinary(std::ostream& os) const {
    Route::writeBinary(os);
    core::io::writeRaw(os, stopDurationMinutes);
}

void StoppingRoute::readBinary(std::istream& is) {
    Route::readBinary(is);
    const int value = core::io::readRaw<int>(is);
    core::io::requireStream(is, "StoppingRoute::readBinary");
    setStopDurationMinutes(value);
}

} // namespace domain