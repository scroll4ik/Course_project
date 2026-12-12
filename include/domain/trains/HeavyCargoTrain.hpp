// HeavyCargoTrain.hpp
#pragma once
#include "domain/trains/FreightTrain.hpp"

namespace domain {

class HeavyCargoTrain : public FreightTrain {
public:
    HeavyCargoTrain();
    HeavyCargoTrain(int id, const std::string& name, double speed,
                    double maxLoadKg, double basePricePerKg,
                    double maxParcelWeightKg);

    double getMaxParcelWeightKg() const noexcept;
    void setMaxParcelWeightKg(double maxParcelWeightKg);

    TrainKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void writeBinary(std::ostream& os) const override;
    void readBinary(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const HeavyCargoTrain& t);
    friend std::istream& operator>>(std::istream& is, HeavyCargoTrain& t);

private:
    double maxParcelWeightKg;
};

} // namespace domain