// include/storage/ScheduleStorage.hpp
#pragma once

#include <ctime>
#include <string>
#include <utility>
#include <vector>

#include "domain/Collections.hpp"
#include "domain/users/Ticket.hpp"

namespace storage {

// Билет из файла вместе с ID владельца; владельца и рейс проверяет менеджер
using OwnedTicket = std::pair<int, domain::Ticket>;

// Файлы данных: users.txt, по файлу на каждый вид рейса (routes_*.txt),
// tickets.txt с билетами клиентов и state.txt с модельным временем
class ScheduleStorage {
public:
    explicit ScheduleStorage(std::string dataDir);

    void savePersons(const domain::PersonRing& persons) const;
    void loadPersons(domain::PersonRing& persons) const;

    void saveRoutes(domain::RouteKind kind, const domain::RouteRing& routes) const;
    void loadRoutes(domain::RouteKind kind, domain::RouteRing& routes) const;

    void saveTickets(const domain::PersonRing& persons) const;
    std::vector<OwnedTicket> loadTickets() const;

    void saveClock(std::time_t now) const;
    bool loadClock(std::time_t& now) const;  // false, если файла ещё нет

private:
    std::string personsPath() const;
    std::string routesPath(domain::RouteKind kind) const;
    std::string ticketsPath() const;
    std::string statePath() const;

    std::string dataDir;
};

} // namespace storage
