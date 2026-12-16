// src/domain/routes/CommuterRoute.cpp
#include "domain/routes/CommuterRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

using core::io::Align;

CommuterRoute::CommuterRoute() : Route(), flatFee(0) {}

void CommuterRoute::setFlatFee(Money flatFee) {
    if (flatFee < 0) {
        throw core::ValidationException("Сбор не может быть отрицательным",
                                        core::ErrorCode::ValueOutOfRange, "CommuterRoute::flatFee");
    }
    this->flatFee = flatFee;
}

RouteKind CommuterRoute::kind() const noexcept { return RouteKind::Commuter; }

void CommuterRoute::printTableHeader(std::ostream& os) const {
    Route::printTableHeader(os);
    core::io::printCell(os, "Сбор, BYN", 9, Align::Right);
}

void CommuterRoute::printTableRow(std::ostream& os) const {
    Route::printTableRow(os);
    core::io::printCell(os, core::io::formatMoney(flatFee), 9, Align::Right);
}

void CommuterRoute::edit() {
    std::cout << "Что изменить:\n1. Поля рейса\n2. Фиксированный сбор\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "CommuterRoute::edit", 0, 2)) {
        case 1: Route::edit(); break;
        case 2: setFlatFee(core::io::toMoney(core::io::inputDouble(std::cin, "Фиксированный сбор, BYN (новое значение): ", "CommuterRoute::flatFee", 0.0))); break;
        default: break;
    }
}

Money CommuterRoute::fixedSurcharge() const noexcept { return flatFee; }

void CommuterRoute::writeExtra(std::ostream& os) const {
    Route::writeExtra(os);
    os << core::io::kColumnSep << core::io::formatMoney(flatFee);
}

void CommuterRoute::readExtra(core::io::RowReader& row) {
    Route::readExtra(row);
    setFlatFee(core::io::toMoney(row.nextDouble("CommuterRoute::flatFee")));
}

std::ostream& operator<<(std::ostream& os, const CommuterRoute& r) {
    r.printTableRow(os);
    return os;
}

std::istream& operator>>(std::istream& is, CommuterRoute& r) {
    is >> static_cast<Route&>(r);
    r.setFlatFee(core::io::toMoney(core::io::inputDouble(is, "Фиксированный сбор, BYN: ", "CommuterRoute::flatFee", 0.0)));
    return is;
}

} // namespace domain
