// include/domain/routes/PassThroughRoute.hpp
#pragma once

#include "domain/routes/Route.hpp"

namespace domain {

class PassThroughRoute : public Route {
public:
    PassThroughRoute();
    PassThroughRoute(int id, Train* train,
                     const std::string& origin, const std::string& destination,
                     const std::string& departureDate, const std::string& departureTime,
                     double ticketPrice, bool seatAccounting, int totalSeats,
                     int skippedStations);

    int getSkippedStations() const noexcept;
    void setSkippedStations(int skippedStations);

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void writeBinary(std::ostream& os) const override;
    void readBinary(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const PassThroughRoute& r);
    friend std::istream& operator>>(std::istream& is, PassThroughRoute& r);

private:
    int skippedStations;
};

} // namespace domain