// include/domain/routes/CommuterRoute.hpp
#pragma once

#include "domain/routes/Route.hpp"

namespace domain {

// Пригородный рейс: фиксированный пригородный сбор прибавляется к тарифу.
class CommuterRoute : public Route {
public:
    CommuterRoute();

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void printTableRow(std::ostream& os) const override;
    void edit() override;

    friend std::ostream& operator<<(std::ostream& os, const CommuterRoute& r);
    friend std::istream& operator>>(std::istream& is, CommuterRoute& r);

protected:
    Money fixedSurcharge() const noexcept override { return flatFee; }
    void writeExtra(std::ostream& os) const override;
    void readExtra(core::io::RowReader& row) override;
private:
    void setFlatFee(Money flatFee);

    Money flatFee;  // копейки
};

} // namespace domain
