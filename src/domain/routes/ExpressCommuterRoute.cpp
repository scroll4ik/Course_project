// src/domain/routes/ExpressCommuterRoute.cpp
#include "domain/routes/ExpressCommuterRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

ExpressCommuterRoute::ExpressCommuterRoute() : CommuterRoute(), surchargePercent(0.0) {}

void ExpressCommuterRoute::setSurchargePercent(double surchargePercent) {
    if (surchargePercent < 0.0 || surchargePercent > 100.0) {
        throw core::ValidationException("Надбавка должна быть от 0 до 100 %",
                                        core::ErrorCode::ValueOutOfRange, "ExpressCommuterRoute::surchargePercent");
    }
    this->surchargePercent = surchargePercent;
}

RouteKind ExpressCommuterRoute::kind() const noexcept { return RouteKind::ExpressCommuter; }

double ExpressCommuterRoute::priceBetween(const std::string& from, const std::string& to) const {
    return CommuterRoute::priceBetween(from, to) * (1.0 + surchargePercent / 100.0);
}

void ExpressCommuterRoute::printTableHeader(std::ostream& os) const {
    CommuterRoute::printTableHeader(os);
    core::io::printCell(os, "Надбавка", 9);
}

void ExpressCommuterRoute::edit() {
    std::cout << "Что изменить:\n1. Поля пригородного рейса\n2. Надбавка за экспресс, %\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "ExpressCommuterRoute::edit", 0, 2)) {
        case 1: CommuterRoute::edit(); break;
        case 2: setSurchargePercent(core::io::inputDouble(std::cin, "Надбавка за экспресс, % (новое значение): ", "ExpressCommuterRoute::surchargePercent", 0.0)); break;
        default: break;
    }
}

void ExpressCommuterRoute::writeText(std::ostream& os) const {
    CommuterRoute::writeText(os);
    os << '\n' << surchargePercent;
}

void ExpressCommuterRoute::readText(std::istream& is) {
    CommuterRoute::readText(is);
    setSurchargePercent(core::io::inputDouble(is, "", "ExpressCommuterRoute::surchargePercent", 0.0));
}

std::ostream& operator<<(std::ostream& os, const ExpressCommuterRoute& r) {
    os << static_cast<const CommuterRoute&>(r);
    core::io::printCell(os, core::io::formatDouble(r.surchargePercent, 1) + " %", 9);
    return os;
}

std::istream& operator>>(std::istream& is, ExpressCommuterRoute& r) {
    is >> static_cast<CommuterRoute&>(r);
    r.setSurchargePercent(core::io::inputDouble(is, "Надбавка за экспресс, %: ", "ExpressCommuterRoute::surchargePercent", 0.0));
    return is;
}

} // namespace domain
