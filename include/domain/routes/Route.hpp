// include/domain/routes/Route.hpp
#pragma once

#include <iostream>
#include <string>

namespace domain {

class Train;

enum class RouteKind {
    Stopping = 1,
    PassThrough = 2
};

class Route {
public:
    Route();
    Route(int id, Train* train,
          const std::string& origin, const std::string& destination,
          const std::string& departureDate, const std::string& departureTime,
          double ticketPrice, bool seatAccounting, int totalSeats);
    virtual ~Route() noexcept = default;

    int getId() const noexcept;
    Train* getTrain() const noexcept;
    int getTrainId() const noexcept;
    int getPendingTrainId() const noexcept;
    const std::string& getOrigin() const noexcept;
    const std::string& getDestination() const noexcept;
    const std::string& getDepartureDate() const noexcept;
    const std::string& getDepartureTime() const noexcept;
    double getTicketPrice() const noexcept;
    bool isSeatAccounting() const noexcept;
    int getTotalSeats() const noexcept;
    int getFreeSeats() const noexcept;

    void setId(int id);
    void setTrain(Train* train);
    void bindTrain(Train* train);
    void setOrigin(const std::string& origin);
    void setDestination(const std::string& destination);
    void setDepartureDate(const std::string& departureDate);
    void setDepartureTime(const std::string& departureTime);
    void setTicketPrice(double ticketPrice);
    void setSeatAccounting(bool seatAccounting);
    void setTotalSeats(int totalSeats);
    void setFreeSeats(int freeSeats);

    bool hasFreeSeats(int count = 1) const noexcept;
    void bookSeats(int count);
    void releaseSeats(int count);

    virtual RouteKind kind() const noexcept = 0;
    virtual void printTableHeader(std::ostream& os) const;

    virtual void writeText(std::ostream& os) const;
    virtual void readText(std::istream& is);
    virtual void writeBinary(std::ostream& os) const;
    virtual void readBinary(std::istream& is);

    friend std::ostream& operator<<(std::ostream& os, const Route& r);
    friend std::istream& operator>>(std::istream& is, Route& r);

protected:
    void validateConsistency() const;

private:
    int id;
    Train* train;
    int pendingTrainId;
    std::string origin;
    std::string destination;
    std::string departureDate;
    std::string departureTime;
    double ticketPrice;
    bool seatAccounting;
    int totalSeats;
    int freeSeats;
};

} // namespace domain