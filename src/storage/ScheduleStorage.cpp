// src/storage/ScheduleStorage.cpp
#include "storage/ScheduleStorage.hpp"

#include <algorithm>
#include <utility>

#include "core/exceptions/Exceptions.hpp"
#include "domain/Factories.hpp"
#include "storage/File.hpp"

namespace storage {

ScheduleStorage::ScheduleStorage(std::string dir) : dataDir(std::move(dir)) {}

std::string ScheduleStorage::personsPath() const { return dataDir + "/users.txt"; }
std::string ScheduleStorage::stationsPath() const { return dataDir + "/stations.txt"; }

std::string ScheduleStorage::routesPath(domain::RouteKind kind) const {
    static const char* names[] = {"commuter", "long_distance", "express_commuter",
                                  "zone_commuter", "high_speed", "night"};
    return dataDir + "/routes_" + names[static_cast<int>(kind) - 1] + ".txt";
}

void ScheduleStorage::savePersonsText(const PersonList& persons) const {
    File file(personsPath());
    file.openWrite();
    file.writeAll<domain::Person>(persons.begin(), persons.end());
}

ScheduleStorage::PersonList ScheduleStorage::loadPersonsText() const {
    if (!File::exists(personsPath())) return {};
    File file(personsPath());
    file.openRead();
    return file.readAll<domain::Person>(domain::makePerson);
}

void ScheduleStorage::saveStationsText(const StationList& stations) const {
    File file(stationsPath());
    file.openWrite();
    file.writeAll<domain::Station>(stations.begin(), stations.end());
}

ScheduleStorage::StationList ScheduleStorage::loadStationsText() const {
    if (!File::exists(stationsPath())) return {};
    File file(stationsPath());
    file.openRead();
    return file.readAll<domain::Station>(domain::makeStation);
}

void ScheduleStorage::saveRoutesText(domain::RouteKind kind, const RouteList& routes) const {
    std::vector<const domain::Route*> ofKind;
    for (const auto& route : routes) {
        if (route->kind() == kind) ofKind.push_back(route.get());
    }
    File file(routesPath(kind));
    file.openWrite();
    file.writeAll<domain::Route>(ofKind.begin(), ofKind.end());
}

void ScheduleStorage::loadRoutesText(domain::RouteKind kind, const StationList& stations,
                                     RouteList& routes) const {
    if (!File::exists(routesPath(kind))) return;
    File file(routesPath(kind));
    file.openRead();
    for (auto& route : file.readAll<domain::Route>(domain::makeRoute)) {
        if (route->kind() != kind) {
            throw core::StorageException("В файле " + routesPath(kind) + " рейс другого вида",
                                         core::ErrorCode::FileCorrupted, "ScheduleStorage::loadRoutesText");
        }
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
        routes.push_back(std::move(route));
    }
}

} // namespace storage
