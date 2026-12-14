#include "storage/ScheduleStorage.hpp"

#include <algorithm>
#include <utility>

#include "core/exceptions/Exceptions.hpp"
#include "storage/File.hpp"

namespace storage {

ScheduleStorage::ScheduleStorage(std::string dir, RouteFactory routes)
    : dataDir(std::move(dir)),
      routeFactory(std::move(routes)) {}

std::string ScheduleStorage::stationsPath() const { return dataDir + "/stations.txt"; }
std::string ScheduleStorage::routesPath() const { return dataDir + "/routes.txt"; }

void ScheduleStorage::saveStationsText(const StationList& stations) const {
    File file(stationsPath());
    file.openWrite();
    file.writeAll<domain::Station>(stations.begin(), stations.end());
}

ScheduleStorage::StationList ScheduleStorage::loadStationsText(StationFactory factory) const {
    if (!File::exists(stationsPath())) return {};
    File file(stationsPath());
    file.openRead();
    return file.readAll<domain::Station>(factory);
}

void ScheduleStorage::saveRoutesText(const RouteList& routes) const {
    File file(routesPath());
    file.openWrite();
    file.writeAll<domain::Route>(routes.begin(), routes.end());
}

ScheduleStorage::RouteList ScheduleStorage::loadRoutesText(const StationList& stations) const {
    if (!File::exists(routesPath())) return {};

    File file(routesPath());
    file.openRead();
    RouteList routes = file.readAll<domain::Route>(routeFactory);

    for (auto& route : routes) {
        std::vector<domain::Station*> list;
        for (int stationId : route->getPendingStationIds()) {
            auto st = std::find_if(stations.begin(), stations.end(),
                                   [stationId](const auto& s) { return s->getId() == stationId; });
            if (st == stations.end()) {
                throw core::StorageException(
                    "Рейс ссылается на несуществующую станцию ID " + std::to_string(stationId),
                    core::ErrorCode::NotFound, "ScheduleStorage::loadRoutesText");
            }
            list.push_back(st->get());
        }
        route->bindStations(list);
    }
    return routes;
}

std::string ScheduleStorage::personsPath() const { return dataDir + "/users.txt"; }

void ScheduleStorage::savePersonsText(const PersonList& persons) const {
    File file(personsPath());
    file.openWrite();
    file.writeAll<domain::Person>(persons.begin(), persons.end());
}

ScheduleStorage::PersonList ScheduleStorage::loadPersonsText(PersonFactory factory) const {
    if (!File::exists(personsPath())) return {};
    File file(personsPath());
    file.openRead();
    return file.readAll<domain::Person>(factory);
}

} // namespace storage
