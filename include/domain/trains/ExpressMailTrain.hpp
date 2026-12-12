// ExpressMailTrain.hpp
#pragma once
#include "domain/trains/PostalTrain.hpp"

namespace domain {

class ExpressMailTrain : public PostalTrain {
public:
    ExpressMailTrain();
    ExpressMailTrain(int id, const std::string& name, double speed,
                     double maxLoadKg, double basePricePerKg,
                     double maxParcelWeightKg, bool supportsFragile,
                     double urgencyMultiplier);

    double getUrgencyMultiplier() const noexcept;
    void setUrgencyMultiplier(double urgencyMultiplier);

    TrainKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void writeBinary(std::ostream& os) const override;
    void readBinary(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const ExpressMailTrain& t);
    friend std::istream& operator>>(std::istream& is, ExpressMailTrain& t);

private:
    double urgencyMultiplier;
};

} // namespace domain