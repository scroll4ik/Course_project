// include/domain/routes/Route.hpp
#pragma once

#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace domain {

class Station;

enum class RouteKind {
    Commuter = 1,
    LongDistance = 2,
    ExpressCommuter = 3,
    ZoneCommuter = 4,
    HighSpeed = 5,
    Night = 6
};

// Все виды рейсов: по этому списку идут загрузка и сохранение (у каждого вида свой файл)
inline constexpr RouteKind kAllRouteKinds[] = {
    RouteKind::Commuter, RouteKind::LongDistance, RouteKind::ExpressCommuter,
    RouteKind::ZoneCommuter, RouteKind::HighSpeed, RouteKind::Night};

// Рейс: поезд с названием и скоростью проходит упорядоченную цепочку станций.
// Первая станция - отправление, последняя - прибытие.
// Сесть и выйти можно там, где рейс останавливается: на вокзалах - любой рейс,
// на станциях - только зональный пригородный.
// Route не владеет станциями: хранит только указатели, а в файл пишет их ID.
// После чтения указатели восстанавливаются через bindStations.
class Route {
public:
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    Route();
    // [не используется] Route(int id, const std::string& trainName, double speed,
          // const std::vector<Station*>& stations,
          // const std::string& departureDate, const std::string& departureTime,
          // double ticketPrice, bool seatAccounting, int totalSeats);
    virtual ~Route() noexcept = default;

    int getId() const noexcept;
    const std::string& getTrainName() const noexcept;
    // [не используется] double getSpeed() const noexcept;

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
    void setTrainName(const std::string& trainName);
    void setSpeed(double speed);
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
    bool stopsAt(std::size_t index) const noexcept;              // можно ли сесть/выйти на станции

    bool hasFreeSeats(int count = 1) const noexcept;
    void bookSeats(int count);
    void releaseSeats(int count);

    virtual RouteKind kind() const noexcept = 0;
    virtual void printTableHeader(std::ostream& os) const;

    virtual void writeText(std::ostream& os) const;
    virtual void readText(std::istream& is);

    // Поиск станции по ID нужен для смены цепочки станций
    using StationFinder = std::function<Station*(int)>;
    virtual void edit(const StationFinder& findStation);

    friend std::ostream& operator<<(std::ostream& os, const Route& r);
    friend std::istream& operator>>(std::istream& is, Route& r);
    double calculatePriceAdvanced(std::size_t from, std::size_t to,
                              double seasonalMultiplier, bool isDiscountEligible) const;
protected:
    void validateConsistency() const;

private:
    static void checkStationIds(const std::vector<int>& ids);
    void checkEndpoints(const std::vector<Station*>& list) const;  // начало и конец - остановки

    int id;
    std::string trainName;
    double speed;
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
