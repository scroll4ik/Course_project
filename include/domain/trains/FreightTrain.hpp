// FreightTrain.hpp
#pragma once
#include "domain/trains/Train.hpp"

namespace domain {

class FreightTrain : public Train {
public:
    FreightTrain();
    FreightTrain(int id, const std::string& name, double speed,
                 double maxLoadKg, double basePricePerKg);

    double getMaxLoadKg() const noexcept;
    double getBasePricePerKg() const noexcept;
    void setMaxLoadKg(double maxLoadKg);
    void setBasePricePerKg(double basePricePerKg);

    TrainKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void writeBinary(std::ostream& os) const override;
    void readBinary(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const FreightTrain& t);
    friend std::istream& operator>>(std::istream& is, FreightTrain& t);

private:
    double maxLoadKg;
    double basePricePerKg;
};

} // namespace domain