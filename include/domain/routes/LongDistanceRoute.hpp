// include/domain/routes/LongDistanceRoute.hpp
#pragma once

#include "domain/routes/Route.hpp"
#include "domain/routes/ComfortClass.hpp"

namespace domain {

// Рейс дальнего следования: класс комфорта и число вагонов.
class LongDistanceRoute : public Route {
public:
    LongDistanceRoute();
    // [не используется] LongDistanceRoute(int id, const std::string& trainName, double speed,
                      // const std::vector<Station*>& stations,
                      // const std::string& departureDate, const std::string& departureTime,
                      // double ticketPrice, bool seatAccounting, int totalSeats,
                      // ComfortClass comfortClass, int carriageCount);

    // [не используется] ComfortClass getComfortClass() const noexcept;
    // [не используется] int getCarriageCount() const noexcept;
    void setComfortClass(ComfortClass comfortClass);
    void setCarriageCount(int carriageCount);

    RouteKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;
    void edit(const StationFinder& findStation) override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const LongDistanceRoute& r);
    friend std::istream& operator>>(std::istream& is, LongDistanceRoute& r);

private:
    ComfortClass comfortClass;
    int carriageCount;
};

} // namespace domain
