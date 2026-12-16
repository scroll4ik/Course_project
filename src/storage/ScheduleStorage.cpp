// src/storage/ScheduleStorage.cpp
#include "storage/ScheduleStorage.hpp"

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"
#include "core/time/SimulationClock.hpp"
#include "domain/Factories.hpp"
#include "domain/users/Client.hpp"
#include "storage/File.hpp"

namespace storage {

ScheduleStorage::ScheduleStorage(std::string dir) : dataDir(std::move(dir)) {}

std::string ScheduleStorage::personsPath() const { return dataDir + "/users.txt"; }
std::string ScheduleStorage::ticketsPath() const { return dataDir + "/tickets.txt"; }
std::string ScheduleStorage::statePath() const { return dataDir + "/state.txt"; }

std::string ScheduleStorage::routesPath(domain::RouteKind kind) const {
    static const char* names[] = {"commuter", "long_distance", "express_commuter",
                                  "zone_commuter", "high_speed", "night"};
    return dataDir + "/routes_" + names[static_cast<int>(kind) - 1] + ".txt";
}

void ScheduleStorage::savePersons(const domain::PersonRing& persons) const {
    File file(personsPath());
    file.openWrite();
    file.writeAll<domain::Person>(persons.cbegin(), persons.cend());
}

void ScheduleStorage::loadPersons(domain::PersonRing& persons) const {
    if (!File::exists(personsPath())) return;
    File file(personsPath());
    file.openRead();
    for (auto& person : file.readAll<domain::Person>(domain::makePerson)) persons.insert(std::move(person));
}

void ScheduleStorage::saveRoutes(domain::RouteKind kind, const domain::RouteRing& routes) const {
    File file(routesPath(kind));
    file.openWrite();
    file.writeAll<domain::Route>(routes.cbegin(), routes.cend());
}

void ScheduleStorage::loadRoutes(domain::RouteKind kind, domain::RouteRing& routes) const {
    if (!File::exists(routesPath(kind))) return;
    File file(routesPath(kind));
    file.openRead();
    for (auto& route : file.readAll<domain::Route>(domain::makeRoute)) {
        if (route->kind() != kind) {
            throw core::StorageException("В файле " + routesPath(kind) + " рейс другого вида",
                                         core::ErrorCode::FileCorrupted, "ScheduleStorage::loadRoutes");
        }
        routes.insert(std::move(route));
    }
}

// Формат: число билетов, затем для каждого ID владельца и поля билета
void ScheduleStorage::saveTickets(const domain::PersonRing& persons) const {
    File file(ticketsPath());
    file.openWrite();
    for (const auto& person : persons) {
        const auto* client = dynamic_cast<const domain::Client*>(person.get());
        if (!client) continue;
        for (const auto& ticket : client->tickets) {
            file.stream() << client->getId() << core::io::kColumnSep;
            ticket.writeText(file.stream());
            file.stream() << '\n';
        }
    }
    file.check("запись билетов");
}

std::vector<OwnedTicket> ScheduleStorage::loadTickets() const {
    std::vector<OwnedTicket> result;
    if (!File::exists(ticketsPath())) return result;
    File file(ticketsPath());
    file.openRead();
    while (file.stream() >> std::ws, file.stream().peek() != std::char_traits<char>::eof()) {
        core::io::RowReader row(core::io::readRowLine(file.stream(), "tickets.txt"));
        const int clientId = row.nextInt("Ticket::clientId", 1);
        domain::Ticket ticket;
        ticket.readRow(row);
        result.emplace_back(clientId, ticket);
    }
    return result;
}

void ScheduleStorage::saveClock(std::time_t now) const {
    File file(statePath());
    file.openWrite();
    file.stream() << core::time::formatDate(now) << ' ' << core::time::formatTime(now) << '\n';
    file.check("запись модельного времени");
}

bool ScheduleStorage::loadClock(std::time_t& now) const {
    if (!File::exists(statePath())) return false;
    File file(statePath());
    file.openRead();
    std::string date, time;
    file.stream() >> date >> time;
    file.check("чтение модельного времени");
    now = core::time::parseDateTime(date, time);
    return true;
}

} // namespace storage
