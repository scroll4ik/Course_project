// src/storage/ScheduleStorage.cpp
#include "storage/ScheduleStorage.hpp"

#include <utility>
#include <vector>

#include "core/exceptions/Exceptions.hpp"
#include "domain/Factories.hpp"
#include "storage/File.hpp"

namespace storage {

ScheduleStorage::ScheduleStorage(std::string dir) : dataDir(std::move(dir)) {}

std::string ScheduleStorage::personsPath() const { return dataDir + "/users.txt"; }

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
    std::vector<const domain::Route*> ofKind;
    for (const auto& route : routes) {
        if (route->kind() == kind) ofKind.push_back(route.get());
    }
    File file(routesPath(kind));
    file.openWrite();
    file.writeAll<domain::Route>(ofKind.begin(), ofKind.end());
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

} // namespace storage
