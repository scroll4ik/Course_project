// include/domain/routes/ExpressCommuterRoute.hpp
#pragma once

#include "domain/routes/CommuterRoute.hpp"

namespace domain {

// Пригородный экспресс: коэффициент вида = 1 + надбавка в процентах.
class ExpressCommuterRoute : public CommuterRoute {
public:
    ExpressCommuterRoute();

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void printTableRow(std::ostream& os) const override;
    void edit() override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const ExpressCommuterRoute& r);
    friend std::istream& operator>>(std::istream& is, ExpressCommuterRoute& r);

protected:
    double kindFactor() const noexcept override { return 1.0 + surchargePercent / 100.0; }

private:
    void setSurchargePercent(double surchargePercent);

    double surchargePercent;
};

} // namespace domain
