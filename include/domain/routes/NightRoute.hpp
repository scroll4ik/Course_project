// include/domain/routes/NightRoute.hpp
#pragma once

#include "domain/routes/LongDistanceRoute.hpp"

namespace domain {

// Ночной рейс: фиксированная доплата за постельное бельё.
class NightRoute : public LongDistanceRoute {
public:
    NightRoute();

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void printTableRow(std::ostream& os) const override;
    void edit() override;

    friend std::ostream& operator<<(std::ostream& os, const NightRoute& r);
    friend std::istream& operator>>(std::istream& is, NightRoute& r);

protected:
    Money fixedSurcharge() const noexcept override { return bedLinenFee; }
protected:
    void writeExtra(std::ostream& os) const override;
    void readExtra(core::io::RowReader& row) override;
private:
    void setBedLinenFee(Money bedLinenFee);

    Money bedLinenFee;  // копейки
};

} // namespace domain
