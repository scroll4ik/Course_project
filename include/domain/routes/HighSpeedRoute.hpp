// include/domain/routes/HighSpeedRoute.hpp
#pragma once

#include "domain/routes/LongDistanceRoute.hpp"

namespace domain {

// Скоростной рейс: коэффициент вида = коэффициент скорости относительно обычного поезда.
class HighSpeedRoute : public LongDistanceRoute {
public:
    HighSpeedRoute();

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void printTableRow(std::ostream& os) const override;
    void edit() override;

    friend std::ostream& operator<<(std::ostream& os, const HighSpeedRoute& r);
    friend std::istream& operator>>(std::istream& is, HighSpeedRoute& r);

protected:
    double kindFactor() const noexcept override { return speedMultiplier; }
    void writeExtra(std::ostream& os) const override;
    void readExtra(core::io::RowReader& row) override;

private:
    void setSpeedMultiplier(double speedMultiplier);

    double speedMultiplier;
};

} // namespace domain
