// include/domain/routes/Route.hpp
#pragma once

#include <iostream>
#include <string>
#include <vector>

namespace domain {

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

// Рейс: поезд проходит упорядоченную цепочку станций - по строке-названию на станцию.
// Первая станция - отправление, последняя - прибытие.
class Route {
public:
    Route();
    virtual ~Route() noexcept = default;

    int getId() const noexcept;
    const std::string& getTrainName() const noexcept;
    const std::vector<std::string>& getStationNames() const noexcept;
    const std::string& getOrigin() const noexcept;        // первая станция
    const std::string& getDestination() const noexcept;   // последняя станция
    const std::string& getDepartureDate() const noexcept;
    const std::string& getDepartureTime() const noexcept;
    double getTicketPrice() const noexcept;
    bool isSeatAccounting() const noexcept;
    int getTotalSeats() const noexcept;
    int getFreeSeats() const noexcept;

    // Есть ли в цепочке обе станции и идёт ли рейс от первой ко второй
    bool connects(const std::string& from, const std::string& to) const noexcept;
    // Цена участка: доля цены по числу перегонов; наследники добавляют свои надбавки
    virtual double priceBetween(const std::string& from, const std::string& to) const;

    bool hasFreeSeats(int count = 1) const noexcept;
    void bookSeats(int count);

    virtual RouteKind kind() const noexcept = 0;
    virtual void printTableHeader(std::ostream& os) const;
    virtual void writeText(std::ostream& os) const;
    virtual void readText(std::istream& is);
    virtual void edit();

    friend std::ostream& operator<<(std::ostream& os, const Route& r);
    friend std::istream& operator>>(std::istream& is, Route& r);

private:
    static std::vector<std::string> readStationNames(std::istream& is, const char* countPrompt, bool interactive);
    static void checkStationNames(const std::vector<std::string>& names);
    std::size_t indexOf(const std::string& name) const noexcept;
    void validateConsistency() const;

    // Сеттеры с проверкой: вызываются только из >>, readText и edit
    void setId(int id);
    void setTrainName(const std::string& trainName);
    void setSpeed(double speed);
    void setDepartureDate(const std::string& departureDate);
    void setDepartureTime(const std::string& departureTime);
    void setTicketPrice(double ticketPrice);
    void setSeatAccounting(bool seatAccounting);
    void setTotalSeats(int totalSeats);
    void setFreeSeats(int freeSeats);

    int id;
    std::string trainName;
    double speed;
    std::vector<std::string> stationNames;
    std::string departureDate;
    std::string departureTime;
    double ticketPrice;
    bool seatAccounting;
    int totalSeats;
    int freeSeats;
};

} // namespace domain
