// include/domain/stations/Station.hpp
#pragma once

#include <iostream>
#include <string>

namespace domain {

enum class StationKind { Terminal = 1, Halt = 2 };

// Остановочный пункт на пути рейса.
// Вокзал принимает все рейсы, станция - только зональные пригородные.
class Station {
public:
    Station() = default;
    // [не используется] Station(int id, std::string name, std::string city);
    virtual ~Station() noexcept = default;

    int getId() const noexcept { return id; }
    const std::string& getName() const noexcept { return name; }
    const std::string& getCity() const noexcept { return city; }

    virtual StationKind kind() const noexcept = 0;
    // true - останавливаются все рейсы, false - только зональные пригородные
    virtual bool servesAllRoutes() const noexcept = 0;
    virtual void printTableHeader(std::ostream& os) const;
    virtual void writeText(std::ostream& os) const;
    virtual void readText(std::istream& is);
    virtual void edit();
    friend std::ostream& operator<<(std::ostream& os, const Station& s);
    friend std::istream& operator>>(std::istream& is, Station& s);

protected:
    void validate() const;

private:
    int id = 0;
    std::string name;
    std::string city;
};

} // namespace domain