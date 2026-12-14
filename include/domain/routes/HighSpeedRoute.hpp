// include/domain/routes/HighSpeedRoute.hpp
#pragma once

#include "domain/routes/LongDistanceRoute.hpp"

namespace domain {

// Скоростной рейс: коэффициент скорости относительно обычного поезда.
class HighSpeedRoute : public LongDistanceRoute {
public:
    HighSpeedRoute();
    // [не используется] HighSpeedRoute(int id, const std::string& trainName, double speed,
                   // const std::vector<Station*>& stations,
                   // const std::string& departureDate, const std::string& departureTime,
                   // double ticketPrice, bool seatAccounting, int totalSeats,
                   // ComfortClass comfortClass, int carriageCount, double speedMultiplier);

    // [не используется] double getSpeedMultiplier() const noexcept;
    void setSpeedMultiplier(double speedMultiplier);

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void edit(const StationFinder& findStation) override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const HighSpeedRoute& r);
    friend std::istream& operator>>(std::istream& is, HighSpeedRoute& r);

private:
    double speedMultiplier;
};

} // namespace domain
