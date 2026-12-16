// include/domain/routes/ZoneCommuterRoute.hpp
#pragma once

#include "domain/routes/CommuterRoute.hpp"

namespace domain {

// Зональный пригородный рейс: число тарифных зон.
// В цену зоны не входят: для зонального тарифа нужны зоны станций участка, а их у названий нет.
class ZoneCommuterRoute : public CommuterRoute {
public:
    ZoneCommuterRoute();

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void printTableRow(std::ostream& os) const override;
    void edit() override;
    friend std::ostream& operator<<(std::ostream& os, const ZoneCommuterRoute& r);
    friend std::istream& operator>>(std::istream& is, ZoneCommuterRoute& r);
protected:
    void writeExtra(std::ostream& os) const override;
    void readExtra(core::io::RowReader& row) override;

private:
    void setZoneCount(int zoneCount);

    int zoneCount;
};

} // namespace domain
