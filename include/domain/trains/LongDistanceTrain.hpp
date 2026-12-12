// LongDistanceTrain.hpp
#pragma once
#include "domain/trains/PassengerTrain.hpp"

namespace domain {

class LongDistanceTrain : public PassengerTrain {
public:
    LongDistanceTrain();
    LongDistanceTrain(int id, const std::string& name, double speed,
                      int totalSeats, double basePricePerKm,
                      ComfortClass comfortClass, int carriageCount);

    ComfortClass getComfortClass() const noexcept;
    int getCarriageCount() const noexcept;
    void setComfortClass(ComfortClass comfortClass) noexcept;
    void setCarriageCount(int carriageCount);

    TrainKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void writeBinary(std::ostream& os) const override;
    void readBinary(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const LongDistanceTrain& t);
    friend std::istream& operator>>(std::istream& is, LongDistanceTrain& t);

private:
    ComfortClass comfortClass;
    int carriageCount;
};

} // namespace domain