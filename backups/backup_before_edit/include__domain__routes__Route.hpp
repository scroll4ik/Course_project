// include/domain/routes/Route.hpp
#pragma once

#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

namespace domain {

class Train;
class Station;

enum class RouteKind {
    Stopping = 1,
    PassThrough = 2
};

// Рейс: поезд проходит упорядоченную цепочку станций.
// Первая станция - отправление, последняя - прибытие.
// Route не владеет ни поездом, ни станциями: хранит только указатели,
// а в файл пишет их ID. После чтения указатели восстанавливаются bindTrain / bindStations.
class Route {
public:
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    Route();
    Route(int id, Train* train, const std::vector<Station*>& stations,
          const std::string& departureDate, const std::string& departureTime,
          double ticketPrice, bool seatAccounting, int totalSeats);
    virtual ~Route() noexcept = default;

    int getId() const noexcept;
    Train* getTrain() const noexcept;
    int getTrainId() const noexcept;
    int getPendingTrainId() const noexcept;

    const std::vector<Station*>& getStations() const noexcept;
    const std::vector<int>& getPendingStationIds() const noexcept;
    const std::string& getOrigin() const;        // название первой станции
    const std::string& getDestination() const;   // название последней станции

    const std::string& getDepartureDate() const noexcept;
    const std::string& getDepartureTime() const noexcept;
    double getTicketPrice() const noexcept;
    bool isSeatAccounting() const noexcept;
    int getTotalSeats() const noexcept;
    int getFreeSeats() const noexcept;

    void setId(int id);
    void setTrain(Train* train);
    void bindTrain(Train* train);
    void setStations(const std::vector<Station*>& stations);
    void bindStations(const std::vector<Station*>& stations);
    void setDepartureDate(const std::string& departureDate);
    void setDepartureTime(const std::string& departureTime);
    void setTicketPrice(double ticketPrice);
    void setSeatAccounting(bool seatAccounting);
    void setTotalSeats(int totalSeats);
    void setFreeSeats(int freeSeats);

    // Работа с цепочкой станций
    bool visits(const Station* station) const noexcept;
    std::size_t indexOf(int stationId) const noexcept;          // npos, если станции нет
    double priceBetween(std::size_t from, std::size_t to) const; // цена участка по числу перегонов
    virtual bool stopsAt(std::size_t index) const noexcept = 0;  // можно ли сесть/выйти на станции

    bool hasFreeSeats(int count = 1) const noexcept;
    void bookSeats(int count);
    void releaseSeats(int count);

    virtual RouteKind kind() const noexcept = 0;
    virtual void printTableHeader(std::ostream& os) const;

    virtual void writeText(std::ostream& os) const;
    virtual void readText(std::istream& is);

    friend std::ostream& operator<<(std::ostream& os, const Route& r);
    friend std::istream& operator>>(std::istream& is, Route& r);
    double calculatePriceAdvanced(std::size_t from, std::size_t to,
                              double seasonalMultiplier, bool isDiscountEligible) const;
protected:
    void validateConsistency() const;

private:
    static void checkStationIds(const std::vector<int>& ids);

    int id;
    Train* train;
    int pendingTrainId;
    std::vector<Station*> stations;
    std::vector<int> pendingStationIds;
    std::string departureDate;
    std::string departureTime;
    double ticketPrice;
    bool seatAccounting;
    int totalSeats;
    int freeSeats;
};

} // namespace domain
