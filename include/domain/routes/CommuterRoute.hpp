// include/domain/routes/CommuterRoute.hpp
#pragma once

#include "domain/routes/Route.hpp"

namespace domain {

// Пригородный рейс: к цене билета добавляется фиксированный сбор.
class CommuterRoute : public Route {
public:
    CommuterRoute();

    RouteKind kind() const noexcept override;
    double priceBetween(const std::string& from, const std::string& to) const override;  // + фиксированный сбор
    void printTableHeader(std::ostream& os) const override;
    void edit() override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const CommuterRoute& r);
    friend std::istream& operator>>(std::istream& is, CommuterRoute& r);

private:
    void setFlatFee(double flatFee);

    double flatFee;
};

} // namespace domain
