// include/domain/stations/TerminalStation.hpp
#pragma once

#include "domain/stations/Station.hpp"

namespace domain {

// Вокзал: на нём останавливаются все рейсы.
class TerminalStation : public Station {
public:
    TerminalStation() = default;
    // [не используется] TerminalStation(int id, std::string name, std::string city, int platforms);

    // [не используется] int getPlatforms() const noexcept { return platforms; }
    void setPlatforms(int platforms);

    StationKind kind() const noexcept override { return StationKind::Terminal; }
    bool servesAllRoutes() const noexcept override { return true; }
    void printTableHeader(std::ostream& os) const override;
    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void edit() override;

    friend std::ostream& operator<<(std::ostream& os, const TerminalStation& s);
    friend std::istream& operator>>(std::istream& is, TerminalStation& s);

private:
    int platforms = 1;
};

} // namespace domain
