#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "domain/routes/Route.hpp"
#include "domain/stations/Station.hpp"
#include "domain/users/Person.hpp"

namespace storage {

class ScheduleStorage {
public:
    using StationList = std::vector<std::unique_ptr<domain::Station>>;
    using RouteList = std::vector<std::unique_ptr<domain::Route>>;

    using StationFactory = std::function<std::unique_ptr<domain::Station>(int)>;
    using RouteFactory = std::function<std::unique_ptr<domain::Route>(int)>;

    ScheduleStorage(std::string dataDir, RouteFactory routeFactory);

    void saveStationsText(const StationList& stations) const;
    StationList loadStationsText(StationFactory factory) const;

    void saveRoutesText(const RouteList& routes) const;
    // Станции нужны, чтобы восстановить указатели рейса по ID
    RouteList loadRoutesText(const StationList& stations) const;
    using PersonList = std::vector<std::unique_ptr<domain::Person>>;
    using PersonFactory = std::function<std::unique_ptr<domain::Person>(int)>;

    void savePersonsText(const PersonList& persons) const;
    PersonList loadPersonsText(PersonFactory factory) const;
private:
    std::string personsPath() const;
    std::string stationsPath() const;
    std::string routesPath() const;

    std::string dataDir;
    RouteFactory routeFactory;
};

} // namespace storage
