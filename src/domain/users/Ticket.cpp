// src/domain/users/Ticket.cpp
#include "domain/users/Ticket.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"
#include "core/time/SimulationClock.hpp"

namespace domain {

using core::time::formatDate;
using core::time::formatTime;

void Ticket::writeText(std::ostream& os) const {
    os << id << ' ' << routeId << ' ' << seats << ' ' << core::io::formatMoney(paid) << '\n'
       << formatDate(purchasedAt) << ' ' << formatTime(purchasedAt) << '\n'
       << formatDate(validUntil) << ' ' << formatTime(validUntil) << '\n'
       << from << '\n' << to;
}

void Ticket::readText(std::istream& is) {
    Ticket t;
    t.id = core::io::inputInt(is, "", "Ticket::id", 1);
    t.routeId = core::io::inputInt(is, "", "Ticket::routeId", 1);
    t.seats = core::io::inputInt(is, "", "Ticket::seats", 1);
    t.paid = core::io::toMoney(core::io::inputDouble(is, "", "Ticket::paid", 0.0));
    std::string date, time;
    is >> date >> time;
    t.purchasedAt = core::time::parseDateTime(date, time);
    is >> date >> time;
    t.validUntil = core::time::parseDateTime(date, time);
    t.from = core::io::inputLine(is, "", "Ticket::from");
    t.to = core::io::inputLine(is, "", "Ticket::to");
    if (t.from == t.to) {
        throw core::ValidationException("Станции билета совпадают", core::ErrorCode::ValueOutOfRange, "Ticket::to");
    }
    *this = t;
}

} // namespace domain
