// include/domain/routes/CommuterRoute.hpp
#pragma once

#include "domain/routes/Route.hpp"

namespace domain {

// Пригородный рейс: к цене билета добавляется фиксированный сбор.
class CommuterRoute : public Route {
public:
    CommuterRoute();
    // [не используется] CommuterRoute(int id, const std::string& trainName, double speed,
                  // const std::vector<Station*>& stations,
                  // const std::string& departureDate, const std::string& departureTime,
                  // double ticketPrice, bool seatAccounting, int totalSeats,
                  // double flatFee);

    // [не используется] double getFlatFee() const noexcept;
    void setFlatFee(double flatFee);

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void edit(const StationFinder& findStation) override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const CommuterRoute& r);
    friend std::istream& operator>>(std::istream& is, CommuterRoute& r);

private:
    double flatFee;
};

} // namespace domain
