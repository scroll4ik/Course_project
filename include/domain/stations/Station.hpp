// include/domain/stations/Station.hpp
#pragma once

#include <iostream>
#include <string>

namespace domain {

enum class StationKind { Passenger = 1, Freight = 2 };

class Station {
public:
    Station() = default;
    Station(int id, std::string name, std::string city);
    virtual ~Station() noexcept = default;

    int getId() const noexcept { return id; }
    const std::string& getName() const noexcept { return name; }
    const std::string& getCity() const noexcept { return city; }

    virtual StationKind kind() const noexcept = 0;
    virtual void printTableHeader(std::ostream& os) const;
    virtual void printRow(std::ostream& os) const;
    virtual void readFields(std::istream& is);

    virtual void writeText(std::ostream& os) const;
    virtual void readText(std::istream& is);

    friend std::ostream& operator<<(std::ostream& os, const Station& s) { s.printRow(os); return os; }
    friend std::istream& operator>>(std::istream& is, Station& s) { s.readFields(is); return is; }

protected:
    void validate() const;

private:
    int id = 0;
    std::string name;
    std::string city;
};

} // namespace domain