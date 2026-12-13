// include/domain/stations/PassengerStation.hpp
#pragma once

#include "domain/stations/Station.hpp"

namespace domain {

class PassengerStation : public Station {
public:
    PassengerStation() = default;
    PassengerStation(int id, std::string name, std::string city, int platforms);

    int getPlatforms() const noexcept { return platforms; }

    StationKind kind() const noexcept override { return StationKind::Passenger; }
    void printTableHeader(std::ostream& os) const override;
    void printRow(std::ostream& os) const override;
    void readFields(std::istream& is) override;
    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;

private:
    void validatePlatforms() const;
    int platforms = 1;
};

} // namespace domain