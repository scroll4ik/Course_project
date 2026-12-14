// include/storage/ScheduleStorage.hpp
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "domain/routes/Route.hpp"
#include "domain/stations/Station.hpp"
#include "domain/users/Person.hpp"

namespace storage {

// Файлы данных: users.txt, stations.txt и по одному файлу на каждый вид рейса (routes_*.txt)
class ScheduleStorage {
public:
    using StationList = std::vector<std::unique_ptr<domain::Station>>;
    using RouteList = std::vector<std::unique_ptr<domain::Route>>;
    using PersonList = std::vector<std::unique_ptr<domain::Person>>;

    explicit ScheduleStorage(std::string dataDir);

    void savePersonsText(const PersonList& persons) const;
    PersonList loadPersonsText() const;

    void saveStationsText(const StationList& stations) const;
    StationList loadStationsText() const;

    // Сохраняет из общего списка только рейсы вида kind
    void saveRoutesText(domain::RouteKind kind, const RouteList& routes) const;
    // Дописывает в routes рейсы вида kind; станции нужны, чтобы восстановить указатели по ID
    void loadRoutesText(domain::RouteKind kind, const StationList& stations, RouteList& routes) const;

private:
    std::string personsPath() const;
    std::string stationsPath() const;
    std::string routesPath(domain::RouteKind kind) const;

    std::string dataDir;
};

} // namespace storage
