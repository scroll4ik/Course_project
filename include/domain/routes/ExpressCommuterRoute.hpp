// include/domain/routes/ExpressCommuterRoute.hpp
#pragma once

#include "domain/routes/CommuterRoute.hpp"

namespace domain {

// Пригородный экспресс: надбавка к цене в процентах.
class ExpressCommuterRoute : public CommuterRoute {
public:
    ExpressCommuterRoute();

    RouteKind kind() const noexcept override;
    double priceBetween(const std::string& from, const std::string& to) const override;  // + надбавка, %
    void printTableHeader(std::ostream& os) const override;
    void edit() override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const ExpressCommuterRoute& r);
    friend std::istream& operator>>(std::istream& is, ExpressCommuterRoute& r);

private:
    void setSurchargePercent(double surchargePercent);

    double surchargePercent;
};

} // namespace domain
