// include/domain/routes/NightRoute.hpp
#pragma once

#include "domain/routes/LongDistanceRoute.hpp"

namespace domain {

// Ночной рейс: плата за постельное бельё.
class NightRoute : public LongDistanceRoute {
public:
    NightRoute();

    RouteKind kind() const noexcept override;
    double priceBetween(const std::string& from, const std::string& to) const override;  // + плата за бельё
    void printTableHeader(std::ostream& os) const override;
    void edit() override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const NightRoute& r);
    friend std::istream& operator>>(std::istream& is, NightRoute& r);

private:
    void setBedLinenFee(double bedLinenFee);

    double bedLinenFee;
};

} // namespace domain
