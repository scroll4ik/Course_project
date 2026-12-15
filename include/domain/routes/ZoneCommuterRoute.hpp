// include/domain/routes/ZoneCommuterRoute.hpp
#pragma once

#include "domain/routes/CommuterRoute.hpp"

namespace domain {

// Зональный пригородный рейс: число тарифных зон.
class ZoneCommuterRoute : public CommuterRoute {
public:
    ZoneCommuterRoute();

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void edit() override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const ZoneCommuterRoute& r);
    friend std::istream& operator>>(std::istream& is, ZoneCommuterRoute& r);

private:
    void setZoneCount(int zoneCount);

    int zoneCount;
};

} // namespace domain
