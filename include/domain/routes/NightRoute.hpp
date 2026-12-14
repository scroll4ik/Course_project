// include/domain/routes/NightRoute.hpp
#pragma once

#include "domain/routes/LongDistanceRoute.hpp"

namespace domain {

// Ночной рейс: плата за постельное бельё.
class NightRoute : public LongDistanceRoute {
public:
    NightRoute();
    // [не используется] NightRoute(int id, const std::string& trainName, double speed,
               // const std::vector<Station*>& stations,
               // const std::string& departureDate, const std::string& departureTime,
               // double ticketPrice, bool seatAccounting, int totalSeats,
               // ComfortClass comfortClass, int carriageCount, double bedLinenFee);

    // [не используется] double getBedLinenFee() const noexcept;
    void setBedLinenFee(double bedLinenFee);

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void edit(const StationFinder& findStation) override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const NightRoute& r);
    friend std::istream& operator>>(std::istream& is, NightRoute& r);

private:
    double bedLinenFee;
};

} // namespace domain
