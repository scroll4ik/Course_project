// include/domain/stations/HaltStation.hpp
#pragma once

#include "domain/stations/Station.hpp"

namespace domain {

// Станция: на ней останавливаются только зональные пригородные рейсы,
// остальные проезжают её без остановки.
class HaltStation : public Station {
public:
    HaltStation() = default;
    // [не используется] HaltStation(int id, std::string name, std::string city, int zoneNumber);

    // [не используется] int getZoneNumber() const noexcept { return zoneNumber; }
    void setZoneNumber(int zoneNumber);

    StationKind kind() const noexcept override { return StationKind::Halt; }
    bool servesAllRoutes() const noexcept override { return false; }
    void printTableHeader(std::ostream& os) const override;
    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void edit() override;

    friend std::ostream& operator<<(std::ostream& os, const HaltStation& s);
    friend std::istream& operator>>(std::istream& is, HaltStation& s);

private:
    int zoneNumber = 1;
};

} // namespace domain
