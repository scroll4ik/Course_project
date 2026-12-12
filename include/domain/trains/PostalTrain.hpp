// PostalTrain.hpp
#pragma once
#include "domain/trains/FreightTrain.hpp"

namespace domain {

class PostalTrain : public FreightTrain {
public:
    PostalTrain();
    PostalTrain(int id, const std::string& name, double speed,
                double maxLoadKg, double basePricePerKg,
                double maxParcelWeightKg, bool supportsFragile);

    double getMaxParcelWeightKg() const noexcept;
    bool getSupportsFragile() const noexcept;
    void setMaxParcelWeightKg(double maxParcelWeightKg);
    void setSupportsFragile(bool supportsFragile) noexcept;

    TrainKind kind() const noexcept override;
    void printTableHeader(std::ostream& os) const override;

    void writeText(std::ostream& os) const override;
    void readText(std::istream& is) override;
    void writeBinary(std::ostream& os) const override;
    void readBinary(std::istream& is) override;

    friend std::ostream& operator<<(std::ostream& os, const PostalTrain& t);
    friend std::istream& operator>>(std::istream& is, PostalTrain& t);

private:
    double maxParcelWeightKg;
    bool supportsFragile;
};

} // namespace domain