// src/domain/routes/ZoneCommuterRoute.cpp
#include "domain/routes/ZoneCommuterRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

using core::io::Align;

ZoneCommuterRoute::ZoneCommuterRoute() : CommuterRoute(), zoneCount(1) {}

void ZoneCommuterRoute::setZoneCount(int zoneCount) {
    if (zoneCount <= 0) {
        throw core::ValidationException("Число зон должно быть больше нуля",
                                        core::ErrorCode::NonPositiveValue, "ZoneCommuterRoute::zoneCount");
    }
    this->zoneCount = zoneCount;
}

RouteKind ZoneCommuterRoute::kind() const noexcept { return RouteKind::ZoneCommuter; }

void ZoneCommuterRoute::printTableHeader(std::ostream& os) const {
    CommuterRoute::printTableHeader(os);
    core::io::printCell(os, "Зон", 4, Align::Right);
}

void ZoneCommuterRoute::printTableRow(std::ostream& os) const {
    CommuterRoute::printTableRow(os);
    core::io::printCell(os, std::to_string(zoneCount), 4, Align::Right);
}

void ZoneCommuterRoute::edit() {
    std::cout << "Что изменить:\n1. Поля пригородного рейса\n2. Число тарифных зон\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "ZoneCommuterRoute::edit", 0, 2)) {
        case 1: CommuterRoute::edit(); break;
        case 2: setZoneCount(core::io::inputInt(std::cin, "Число тарифных зон (новое значение): ", "ZoneCommuterRoute::zoneCount", 1)); break;
        default: break;
    }
}

std::ostream& operator<<(std::ostream& os, const ZoneCommuterRoute& r) {
    r.printTableRow(os);
    return os;
}

std::istream& operator>>(std::istream& is, ZoneCommuterRoute& r) {
    is >> static_cast<CommuterRoute&>(r);
    r.setZoneCount(core::io::inputInt(is, "Число тарифных зон: ", "ZoneCommuterRoute::zoneCount", 1));
    return is;
}
void ZoneCommuterRoute::writeExtra(std::ostream& os) const {
    CommuterRoute::writeExtra(os);
    os << core::io::kColumnSep << zoneCount;
}

void ZoneCommuterRoute::readExtra(core::io::RowReader& row) {
    CommuterRoute::readExtra(row);
    setZoneCount(row.nextInt("ZoneCommuterRoute::zoneCount", 1));
}
} // namespace domain
