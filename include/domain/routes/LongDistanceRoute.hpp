// include/domain/routes/LongDistanceRoute.hpp
#pragma once

#include "domain/routes/ComfortClass.hpp"
#include "domain/routes/Route.hpp"

namespace domain {

// Рейс дальнего следования: класс комфорта (коэффициент 1,0 / 1,5 / 2,5) и число вагонов.
class LongDistanceRoute : public Route {
public:
    LongDistanceRoute();

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void printTableRow(std::ostream& os) const override;
    void edit() override;

    friend std::ostream& operator<<(std::ostream& os, const LongDistanceRoute& r);
    friend std::istream& operator>>(std::istream& is, LongDistanceRoute& r);

protected:
    double comfortFactor() const noexcept override;
    void writeExtra(std::ostream& os) const override;
    void readExtra(core::io::RowReader& row) override;
private:
    void setComfortClass(ComfortClass comfortClass);
    void setCarriageCount(int carriageCount);

    ComfortClass comfortClass;
    int carriageCount;
};

} // namespace domain
