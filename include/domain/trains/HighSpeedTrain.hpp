// HighSpeedTrain.hpp
#pragma once
#include "domain/trains/LongDistanceTrain.hpp"

namespace domain {

class HighSpeedTrain : public LongDistanceTrain {
public:
    HighSpeedTrain();
    HighSpeedTrain(int id, const std::string& name, double speed,
                   int totalSeats, double basePricePerKm,
                   ComfortClass comfortClass, int carriageCount,
                   double speedMultiplier);

    double getSpeedMultiplier() const noexcept;
    void setSpeedMultiplier(double speedMultiplier);

    TrainKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void writeBinary(std::ostream& os) const override;
    void readBinary(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const HighSpeedTrain& t);
    friend std::istream& operator>>(std::istream& is, HighSpeedTrain& t);

private:
    double speedMultiplier;
};

} // namespace domain