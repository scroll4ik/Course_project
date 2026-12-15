// include/domain/routes/LongDistanceRoute.hpp
#pragma once

#include "domain/routes/Route.hpp"
#include "domain/routes/ComfortClass.hpp"

namespace domain {

// Рейс дальнего следования: класс комфорта и число вагонов.
class LongDistanceRoute : public Route {
public:
    LongDistanceRoute();

    RouteKind kind() const noexcept override;
    double priceBetween(const std::string& from, const std::string& to) const override;  // × коэффициент комфорта
    void printTableHeader(std::ostream& os) const override;
    void edit() override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const LongDistanceRoute& r);
    friend std::istream& operator>>(std::istream& is, LongDistanceRoute& r);

private:
    void setComfortClass(ComfortClass comfortClass);
    void setCarriageCount(int carriageCount);

    ComfortClass comfortClass;
    int carriageCount;
};

} // namespace domain
