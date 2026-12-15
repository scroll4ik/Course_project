// include/domain/routes/HighSpeedRoute.hpp
#pragma once

#include "domain/routes/LongDistanceRoute.hpp"

namespace domain {

// Скоростной рейс: коэффициент скорости относительно обычного поезда.
class HighSpeedRoute : public LongDistanceRoute {
public:
    HighSpeedRoute();

    RouteKind kind() const noexcept override;
    double priceBetween(const std::string& from, const std::string& to) const override;  // × коэффициент скорости
    void printTableHeader(std::ostream& os) const override;
    void edit() override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const HighSpeedRoute& r);
    friend std::istream& operator>>(std::istream& is, HighSpeedRoute& r);

private:
    void setSpeedMultiplier(double speedMultiplier);

    double speedMultiplier;
};

} // namespace domain
