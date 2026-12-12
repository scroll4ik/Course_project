// CommuterTrain.hpp
#pragma once
#include "domain/trains/PassengerTrain.hpp"

namespace domain {

class CommuterTrain : public PassengerTrain {
public:
    CommuterTrain();
    CommuterTrain(int id, const std::string& name, double speed,
                  int totalSeats, double basePricePerKm, double flatFee);

    double getFlatFee() const noexcept;
    void setFlatFee(double flatFee);

    TrainKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void writeBinary(std::ostream& os) const override;
    void readBinary(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const CommuterTrain& t);
    friend std::istream& operator>>(std::istream& is, CommuterTrain& t);

private:
    double flatFee;
};

} // namespace domain