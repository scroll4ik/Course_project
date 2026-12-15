// include/domain/routes/PassThroughRoute.hpp
#pragma once

#include "domain/routes/Route.hpp"

namespace domain {

// Проходной рейс: проезжает промежуточные станции без остановки,
// сесть и выйти можно только на первой и последней.
class PassThroughRoute : public Route {
public:
    PassThroughRoute() = default;
    PassThroughRoute(int id, Train* train, const std::vector<Station*>& stations,
                     const std::string& departureDate, const std::string& departureTime,
                     double ticketPrice, bool seatAccounting, int totalSeats);

    // Число станций, которые поезд проезжает без остановки
    int getSkippedStations() const noexcept;

    RouteKind kind() const noexcept override;
    bool stopsAt(std::size_t index) const noexcept override;
    void printTableHeader(std::ostream& os) const override;

    friend std::ostream& operator<<(std::ostream& os, const PassThroughRoute& r);
};

} // namespace domain
