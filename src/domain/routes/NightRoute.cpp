// src/domain/routes/NightRoute.cpp
#include "domain/routes/NightRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

using core::io::Align;

NightRoute::NightRoute() : LongDistanceRoute(), bedLinenFee(0) {}

void NightRoute::setBedLinenFee(Money bedLinenFee) {
    if (bedLinenFee < 0) {
        throw core::ValidationException("Плата за бельё не может быть отрицательной",
                                        core::ErrorCode::ValueOutOfRange, "NightRoute::bedLinenFee");
    }
    this->bedLinenFee = bedLinenFee;
}

RouteKind NightRoute::kind() const noexcept { return RouteKind::Night; }

void NightRoute::printTableHeader(std::ostream& os) const {
    LongDistanceRoute::printTableHeader(os);
    core::io::printCell(os, "Бельё, BYN", 10, Align::Right);
}

void NightRoute::printTableRow(std::ostream& os) const {
    LongDistanceRoute::printTableRow(os);
    core::io::printCell(os, core::io::formatMoney(bedLinenFee), 10, Align::Right);
}

void NightRoute::edit() {
    std::cout << "Что изменить:\n1. Поля рейса дальнего следования\n2. Плата за бельё\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "NightRoute::edit", 0, 2)) {
        case 1: LongDistanceRoute::edit(); break;
        case 2: setBedLinenFee(core::io::toMoney(core::io::inputDouble(std::cin, "Плата за бельё, BYN (новое значение): ", "NightRoute::bedLinenFee", 0.0))); break;
        default: break;
    }
}

void NightRoute::writeText(std::ostream& os) const {
    LongDistanceRoute::writeText(os);
    os << '\n' << core::io::formatMoney(bedLinenFee);
}

void NightRoute::readText(std::istream& is) {
    LongDistanceRoute::readText(is);
    setBedLinenFee(core::io::toMoney(core::io::inputDouble(is, "", "NightRoute::bedLinenFee", 0.0)));
}

std::ostream& operator<<(std::ostream& os, const NightRoute& r) {
    r.printTableRow(os);
    return os;
}

std::istream& operator>>(std::istream& is, NightRoute& r) {
    is >> static_cast<LongDistanceRoute&>(r);
    r.setBedLinenFee(core::io::toMoney(core::io::inputDouble(is, "Плата за бельё, BYN: ", "NightRoute::bedLinenFee", 0.0)));
    return is;
}

} // namespace domain
