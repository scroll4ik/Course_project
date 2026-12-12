// include/domain/routes/StoppingRoute.hpp
#pragma once

#include "domain/routes/Route.hpp"

namespace domain {

class StoppingRoute : public Route {
public:
    StoppingRoute();
    StoppingRoute(int id, Train* train,
                  const std::string& origin, const std::string& destination,
                  const std::string& departureDate, const std::string& departureTime,
                  double ticketPrice, bool seatAccounting, int totalSeats,
                  int stopDurationMinutes);

    int getStopDurationMinutes() const noexcept;
    void setStopDurationMinutes(int stopDurationMinutes);

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void writeBinary(std::ostream& os) const override;
    void readBinary(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const StoppingRoute& r);
    friend std::istream& operator>>(std::istream& is, StoppingRoute& r);

private:
    int stopDurationMinutes;
};

} // namespace domain