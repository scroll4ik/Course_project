// src/domain/routes/HighSpeedRoute.cpp
#include "domain/routes/HighSpeedRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

using core::io::Align;

HighSpeedRoute::HighSpeedRoute() : LongDistanceRoute(), speedMultiplier(1.0) {}

void HighSpeedRoute::setSpeedMultiplier(double speedMultiplier) {
    if (speedMultiplier < 1.0) {
        throw core::ValidationException("Коэффициент скорости должен быть не меньше 1",
                                        core::ErrorCode::ValueOutOfRange, "HighSpeedRoute::speedMultiplier");
    }
    this->speedMultiplier = speedMultiplier;
}

RouteKind HighSpeedRoute::kind() const noexcept { return RouteKind::HighSpeed; }

void HighSpeedRoute::printTableHeader(std::ostream& os) const {
    LongDistanceRoute::printTableHeader(os);
    core::io::printCell(os, "Коэф.", 5, Align::Right);
}

void HighSpeedRoute::printTableRow(std::ostream& os) const {
    LongDistanceRoute::printTableRow(os);
    core::io::printCell(os, core::io::formatDouble(speedMultiplier, 2), 5, Align::Right);
}

void HighSpeedRoute::edit() {
    std::cout << "Что изменить:\n1. Поля рейса дальнего следования\n2. Коэффициент скорости\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "HighSpeedRoute::edit", 0, 2)) {
        case 1: LongDistanceRoute::edit(); break;
        case 2: setSpeedMultiplier(core::io::inputDouble(std::cin, "Коэффициент скорости (новое значение): ", "HighSpeedRoute::speedMultiplier", 1.0)); break;
        default: break;
    }
}

double HighSpeedRoute::kindFactor() const noexcept { return speedMultiplier; }

void HighSpeedRoute::writeExtra(std::ostream& os) const {
    LongDistanceRoute::writeExtra(os);
    os << core::io::kColumnSep << speedMultiplier;
}

void HighSpeedRoute::readExtra(core::io::RowReader& row) {
    LongDistanceRoute::readExtra(row);
    setSpeedMultiplier(row.nextDouble("HighSpeedRoute::speedMultiplier"));
}

std::ostream& operator<<(std::ostream& os, const HighSpeedRoute& r) {
    r.printTableRow(os);
    return os;
}

std::istream& operator>>(std::istream& is, HighSpeedRoute& r) {
    is >> static_cast<LongDistanceRoute&>(r);
    r.setSpeedMultiplier(core::io::inputDouble(is, "Коэффициент скорости: ", "HighSpeedRoute::speedMultiplier", 1.0));
    return is;
}

} // namespace domain
