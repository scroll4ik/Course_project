// src/domain/routes/ZoneCommuterRoute.cpp
#include "domain/routes/ZoneCommuterRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

ZoneCommuterRoute::ZoneCommuterRoute() : CommuterRoute(), zoneCount(1) {}

// [не используется] ZoneCommuterRoute::ZoneCommuterRoute(int id, const std::string& trainName, double speed,
//                                      const std::vector<Station*>& stations,
//                                      const std::string& departureDate, const std::string& departureTime,
//                                      double ticketPrice, bool seatAccounting, int totalSeats,
//                                      double flatFee, int zoneCount)
//     : CommuterRoute(id, trainName, speed, stations, departureDate, departureTime,
//                    ticketPrice, seatAccounting, totalSeats, flatFee),
//       zoneCount(1) {
//     setZoneCount(zoneCount);
// }

// [не используется] int ZoneCommuterRoute::getZoneCount() const noexcept { return zoneCount; }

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
    core::io::printCell(os, "Зон", 5);
}

void ZoneCommuterRoute::edit(const StationFinder& findStation) {
    std::cout << "Что изменить:\n1. Поля пригородного рейса\n2. Число тарифных зон\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "ZoneCommuterRoute::edit", 0, 2)) {
        case 1: CommuterRoute::edit(findStation); break;
        case 2: setZoneCount(core::io::inputInt(std::cin, "Число тарифных зон (новое значение): ", "ZoneCommuterRoute::zoneCount", 1)); break;
        default: break;
    }
}

void ZoneCommuterRoute::writeText(std::ostream& os) const {
    CommuterRoute::writeText(os);
    os << '\n' << zoneCount;
}

void ZoneCommuterRoute::readText(std::istream& is) {
    CommuterRoute::readText(is);
    setZoneCount(core::io::inputInt(is, "", "ZoneCommuterRoute::zoneCount", 1));
}

std::ostream& operator<<(std::ostream& os, const ZoneCommuterRoute& r) {
    os << static_cast<const CommuterRoute&>(r);
    core::io::printCell(os, std::to_string(r.zoneCount), 5);
    return os;
}

std::istream& operator>>(std::istream& is, ZoneCommuterRoute& r) {
    is >> static_cast<CommuterRoute&>(r);
    r.setZoneCount(core::io::inputInt(is, "Число тарифных зон: ", "ZoneCommuterRoute::zoneCount", 1));
    return is;
}

} // namespace domain
