// src/domain/routes/PassThroughRoute.cpp
#include "domain/routes/PassThroughRoute.hpp"

#include "core/io/Format.hpp"

namespace domain {

PassThroughRoute::PassThroughRoute(int id, Train* train, const std::vector<Station*>& stations,
                                   const std::string& departureDate, const std::string& departureTime,
                                   double ticketPrice, bool seatAccounting, int totalSeats)
    : Route(id, train, stations, departureDate, departureTime,
            ticketPrice, seatAccounting, totalSeats) {}

int PassThroughRoute::getSkippedStations() const noexcept {
    const auto count = static_cast<int>(getPendingStationIds().size());
    return count > 2 ? count - 2 : 0;
}

RouteKind PassThroughRoute::kind() const noexcept { return RouteKind::PassThrough; }

bool PassThroughRoute::stopsAt(std::size_t index) const noexcept {
    return index == 0 || index + 1 == getStations().size();
}

void PassThroughRoute::printTableHeader(std::ostream& os) const {
    Route::printTableHeader(os);
    core::io::printCell(os, "Пропуск ст.", 12);
}

std::ostream& operator<<(std::ostream& os, const PassThroughRoute& r) {
    os << static_cast<const Route&>(r);
    core::io::printCell(os, std::to_string(r.getSkippedStations()), 12);
    return os;
}

} // namespace domain
