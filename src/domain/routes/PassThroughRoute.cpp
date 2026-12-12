// src/domain/routes/PassThroughRoute.cpp
#include "domain/routes/PassThroughRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

PassThroughRoute::PassThroughRoute() : Route(), skippedStations(0) {}

PassThroughRoute::PassThroughRoute(int id, Train* train,
                                   const std::string& origin, const std::string& destination,
                                   const std::string& departureDate, const std::string& departureTime,
                                   double ticketPrice, bool seatAccounting, int totalSeats,
                                   int skippedStations)
    : Route(id, train, origin, destination, departureDate, departureTime,
            ticketPrice, seatAccounting, totalSeats),
      skippedStations(0) {
    setSkippedStations(skippedStations);
}

int PassThroughRoute::getSkippedStations() const noexcept { return skippedStations; }

void PassThroughRoute::setSkippedStations(int skippedStations) {
    if (skippedStations < 0) {
        throw core::ValidationException("Число пропускаемых станций не может быть отрицательным",
                                        core::ErrorCode::ValueOutOfRange,
                                        "PassThroughRoute::skippedStations");
    }
    this->skippedStations = skippedStations;
}

RouteKind PassThroughRoute::kind() const noexcept { return RouteKind::PassThrough; }

void PassThroughRoute::printTableHeader(std::ostream& os) const {
    Route::printTableHeader(os);
    core::io::printCell(os, "Пропуск ст.", 12);
}

std::istream& operator>>(std::istream& is, PassThroughRoute& r) {
    is >> static_cast<Route&>(r);
    r.setSkippedStations(core::io::inputInt(
        is, "Сколько станций проезжает без остановки: ", "PassThroughRoute::skippedStations"));
    return is;
}

std::ostream& operator<<(std::ostream& os, const PassThroughRoute& r) {
    os << static_cast<const Route&>(r);
    core::io::printCell(os, std::to_string(r.skippedStations), 12);
    return os;
}

void PassThroughRoute::writeText(std::ostream& os) const {
    Route::writeText(os);
    os << '\n' << skippedStations;
}

void PassThroughRoute::readText(std::istream& is) {
    Route::readText(is);
    setSkippedStations(core::io::inputInt(is, "", "PassThroughRoute::skippedStations"));
}

void PassThroughRoute::writeBinary(std::ostream& os) const {
    Route::writeBinary(os);
    core::io::writeRaw(os, skippedStations);
}

void PassThroughRoute::readBinary(std::istream& is) {
    Route::readBinary(is);
    const int value = core::io::readRaw<int>(is);
    core::io::requireStream(is, "PassThroughRoute::readBinary");
    setSkippedStations(value);
}

} // namespace domain