// src/domain/routes/StoppingRoute.cpp
#include "domain/routes/StoppingRoute.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"

namespace domain {

StoppingRoute::StoppingRoute() : Route(), stopDurationMinutes(0) {}

StoppingRoute::StoppingRoute(int id, Train* train, const std::vector<Station*>& stations,
                             const std::string& departureDate, const std::string& departureTime,
                             double ticketPrice, bool seatAccounting, int totalSeats,
                             int stopDurationMinutes)
    : Route(id, train, stations, departureDate, departureTime,
            ticketPrice, seatAccounting, totalSeats),
      stopDurationMinutes(0) {
    setStopDurationMinutes(stopDurationMinutes);
}

int StoppingRoute::getStopDurationMinutes() const noexcept { return stopDurationMinutes; }

void StoppingRoute::setStopDurationMinutes(int stopDurationMinutes) {
    if (stopDurationMinutes < 0) {
        throw core::ValidationException("Длительность стоянки не может быть отрицательной",
                                        core::ErrorCode::ValueOutOfRange,
                                        "StoppingRoute::stopDurationMinutes");
    }
    this->stopDurationMinutes = stopDurationMinutes;
}

RouteKind StoppingRoute::kind() const noexcept { return RouteKind::Stopping; }

bool StoppingRoute::stopsAt(std::size_t index) const noexcept {
    return index < getStations().size();
}

void StoppingRoute::printTableHeader(std::ostream& os) const {
    Route::printTableHeader(os);
    core::io::printCell(os, "Стоянка(мин)", 13);
}

std::istream& operator>>(std::istream& is, StoppingRoute& r) {
    is >> static_cast<Route&>(r);
    r.setStopDurationMinutes(core::io::inputInt(
        is, "Длительность стоянки на станции (мин): ", "StoppingRoute::stopDurationMinutes"));
    return is;
}

std::ostream& operator<<(std::ostream& os, const StoppingRoute& r) {
    os << static_cast<const Route&>(r);
    core::io::printCell(os, std::to_string(r.stopDurationMinutes), 13);
    return os;
}

void StoppingRoute::writeText(std::ostream& os) const {
    Route::writeText(os);
    os << '\n' << stopDurationMinutes;
}

void StoppingRoute::readText(std::istream& is) {
    Route::readText(is);
    setStopDurationMinutes(core::io::inputInt(is, "", "StoppingRoute::stopDurationMinutes"));
}
void StoppingRoute::edit(const TrainFinder& findTrain, const StationFinder& findStation) {
    std::cout << "Что изменить:\n1. Общие поля рейса\n2. Длительность стоянки\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "StoppingRoute::edit", 0, 2)) {
        case 1: Route::edit(findTrain, findStation); break;
        case 2:
            setStopDurationMinutes(core::io::inputInt(std::cin, "Новая длительность стоянки (мин): ",
                                                      "StoppingRoute::stopDurationMinutes", 0));
            break;
        default: break;
    }
}

} // namespace domain