// include/domain/routes/ExpressCommuterRoute.hpp
#pragma once

#include "domain/routes/CommuterRoute.hpp"

namespace domain {

// Пригородный экспресс: надбавка к цене в процентах.
class ExpressCommuterRoute : public CommuterRoute {
public:
    ExpressCommuterRoute();
    // [не используется] ExpressCommuterRoute(int id, const std::string& trainName, double speed,
                         // const std::vector<Station*>& stations,
                         // const std::string& departureDate, const std::string& departureTime,
                         // double ticketPrice, bool seatAccounting, int totalSeats,
                         // double flatFee, double surchargePercent);

    // [не используется] double getSurchargePercent() const noexcept;
    void setSurchargePercent(double surchargePercent);

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void edit(const StationFinder& findStation) override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const ExpressCommuterRoute& r);
    friend std::istream& operator>>(std::istream& is, ExpressCommuterRoute& r);

private:
    double surchargePercent;
};

} // namespace domain
