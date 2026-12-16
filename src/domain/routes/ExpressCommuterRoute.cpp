// src/domain/routes/ExpressCommuterRoute.cpp
#include "domain/routes/ExpressCommuterRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

using core::io::Align;

ExpressCommuterRoute::ExpressCommuterRoute() : CommuterRoute(), surchargePercent(0.0) {}

void ExpressCommuterRoute::setSurchargePercent(double surchargePercent) {
    if (surchargePercent < 0.0 || surchargePercent > 100.0) {
        throw core::ValidationException("Надбавка должна быть от 0 до 100 %",
                                        core::ErrorCode::ValueOutOfRange, "ExpressCommuterRoute::surchargePercent");
    }
    this->surchargePercent = surchargePercent;
}

RouteKind ExpressCommuterRoute::kind() const noexcept { return RouteKind::ExpressCommuter; }

void ExpressCommuterRoute::printTableHeader(std::ostream& os) const {
    CommuterRoute::printTableHeader(os);
    core::io::printCell(os, "Надбавка", 8, Align::Right);
}

void ExpressCommuterRoute::printTableRow(std::ostream& os) const {
    CommuterRoute::printTableRow(os);
    core::io::printCell(os, core::io::formatDouble(surchargePercent, 1) + " %", 8, Align::Right);
}

void ExpressCommuterRoute::edit() {
    std::cout << "Что изменить:\n1. Поля пригородного рейса\n2. Надбавка за экспресс, %\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "ExpressCommuterRoute::edit", 0, 2)) {
        case 1: CommuterRoute::edit(); break;
        case 2: setSurchargePercent(core::io::inputDouble(std::cin, "Надбавка за экспресс, % (новое значение): ", "ExpressCommuterRoute::surchargePercent", 0.0)); break;
        default: break;
    }
}

double ExpressCommuterRoute::kindFactor() const noexcept { return 1.0 + surchargePercent / 100.0; }

void ExpressCommuterRoute::writeExtra(std::ostream& os) const {
    CommuterRoute::writeExtra(os);
    os << core::io::kColumnSep << surchargePercent;
}

void ExpressCommuterRoute::readExtra(core::io::RowReader& row) {
    CommuterRoute::readExtra(row);
    setSurchargePercent(row.nextDouble("ExpressCommuterRoute::surchargePercent"));
}

std::ostream& operator<<(std::ostream& os, const ExpressCommuterRoute& r) {
    r.printTableRow(os);
    return os;
}

std::istream& operator>>(std::istream& is, ExpressCommuterRoute& r) {
    is >> static_cast<CommuterRoute&>(r);
    r.setSurchargePercent(core::io::inputDouble(is, "Надбавка за экспресс, %: ", "ExpressCommuterRoute::surchargePercent", 0.0));
    return is;
}

} // namespace domain
