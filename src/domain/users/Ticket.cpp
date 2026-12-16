// src/domain/users/Ticket.cpp
#include "domain/users/Ticket.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"
#include "core/time/SimulationClock.hpp"

namespace domain {

using core::time::formatDate;
using core::time::formatTime;

bool Ticket::isActive(std::time_t now) const noexcept { return now <= validUntil; }

namespace {

std::string dateTimeCell(std::time_t moment) { return formatDate(moment) + ' ' + formatTime(moment); }

std::time_t parseCell(const std::string& cell) {
    const auto space = cell.find(' ');
    if (space == std::string::npos) {
        throw core::ValidationException("Ожидались дата и время", core::ErrorCode::ValidationError, "Ticket::time");
    }
    return core::time::parseDateTime(cell.substr(0, space), core::io::trimmed(cell.substr(space)));
}

} // namespace

// id | рейс | мест | оплата | куплен | действует до | откуда | куда
void Ticket::writeText(std::ostream& os) const {
    using core::io::kColumnSep;
    os << id << kColumnSep << routeId << kColumnSep << seats << kColumnSep << core::io::formatMoney(paid)
       << kColumnSep << dateTimeCell(purchasedAt) << kColumnSep << dateTimeCell(validUntil)
       << kColumnSep << core::io::cleanCell(from) << kColumnSep << core::io::cleanCell(to);
}

void Ticket::readRow(core::io::RowReader& row) {
    Ticket t;
    t.id = row.nextInt("Ticket::id", 1);
    t.routeId = row.nextInt("Ticket::routeId", 1);
    t.seats = row.nextInt("Ticket::seats", 1);
    t.paid = core::io::toMoney(row.nextDouble("Ticket::paid"));
    t.purchasedAt = parseCell(row.next("Ticket::purchasedAt"));
    t.validUntil = parseCell(row.next("Ticket::validUntil"));
    t.from = row.next("Ticket::from");
    t.to = row.next("Ticket::to");
    if (t.from == t.to) {
        throw core::ValidationException("Станции билета совпадают", core::ErrorCode::ValueOutOfRange, "Ticket::to");
    }
    *this = t;
}

} // namespace domain
