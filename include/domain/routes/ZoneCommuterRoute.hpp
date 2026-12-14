// include/domain/routes/ZoneCommuterRoute.hpp
#pragma once

#include "domain/routes/CommuterRoute.hpp"

namespace domain {

// Зональный пригородный рейс: число тарифных зон.
class ZoneCommuterRoute : public CommuterRoute {
public:
    ZoneCommuterRoute();
    // [не используется] ZoneCommuterRoute(int id, const std::string& trainName, double speed,
                      // const std::vector<Station*>& stations,
                      // const std::string& departureDate, const std::string& departureTime,
                      // double ticketPrice, bool seatAccounting, int totalSeats,
                      // double flatFee, int zoneCount);

    // [не используется] int getZoneCount() const noexcept;
    void setZoneCount(int zoneCount);

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void edit(const StationFinder& findStation) override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const ZoneCommuterRoute& r);
    friend std::istream& operator>>(std::istream& is, ZoneCommuterRoute& r);

private:
    int zoneCount;
};

} // namespace domain
