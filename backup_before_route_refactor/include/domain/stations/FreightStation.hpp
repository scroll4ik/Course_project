// include/domain/stations/FreightStation.hpp
#pragma once

#include "domain/stations/Station.hpp"

namespace domain {

class FreightStation : public Station {
public:
    FreightStation() = default;
    FreightStation(int id, std::string name, std::string city, double warehouseCapacityKg);

    double getWarehouseCapacityKg() const noexcept { return warehouseCapacityKg; }

    StationKind kind() const noexcept override { return StationKind::Freight; }
    void printTableHeader(std::ostream& os) const override;
    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void edit() override;
    friend std::ostream& operator<<(std::ostream& os, const FreightStation& s);
    friend std::istream& operator>>(std::istream& is, FreightStation& s);
private:
    void validateCapacity() const;
    double warehouseCapacityKg = 1.0;
};

} // namespace domain