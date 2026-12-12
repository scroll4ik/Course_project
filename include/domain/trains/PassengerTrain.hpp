// PassengerTrain.hpp
#pragma once
#include "domain/trains/Train.hpp"

namespace domain {

class PassengerTrain : public Train {
public:
    PassengerTrain();
    PassengerTrain(int id, const std::string& name, double speed,
                   int totalSeats, double basePricePerKm);

    int getTotalSeats() const noexcept;
    double getBasePricePerKm() const noexcept;
    void setTotalSeats(int totalSeats);
    void setBasePricePerKm(double basePricePerKm);

    TrainKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void writeBinary(std::ostream& os) const override;
    void readBinary(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const PassengerTrain& t);
    friend std::istream& operator>>(std::istream& is, PassengerTrain& t);

private:
    int totalSeats;
    double basePricePerKm;
};

} // namespace domain