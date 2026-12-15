// include/domain/routes/StoppingRoute.hpp
#pragma once

#include "domain/routes/Route.hpp"

namespace domain {

class StoppingRoute : public Route {
public:
    StoppingRoute();
    StoppingRoute(int id, Train* train, const std::vector<Station*>& stations,
                  const std::string& departureDate, const std::string& departureTime,
                  double ticketPrice, bool seatAccounting, int totalSeats,
                  int stopDurationMinutes);

    int getStopDurationMinutes() const noexcept;
    void setStopDurationMinutes(int stopDurationMinutes);

    RouteKind kind() const noexcept override;
    bool stopsAt(std::size_t index) const noexcept override;  // останавливается на всех станциях
    void printTableHeader(std::ostream& os) const override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void edit(const TrainFinder& findTrain, const StationFinder& findStation) override;


    friend std::ostream& operator<<(std::ostream& os, const StoppingRoute& r);
    friend std::istream& operator>>(std::istream& is, StoppingRoute& r);

private:
    int stopDurationMinutes;
};

} // namespace domain