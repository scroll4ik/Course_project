#include "storage/ScheduleStorage.hpp"

#include <utility>

#include "core/exceptions/Exceptions.hpp"
#include "storage/File.hpp"

namespace storage {

ScheduleStorage::ScheduleStorage(std::string dir, TrainFactory trains, RouteFactory routes)
    : dataDir(std::move(dir)),
      trainFactory(std::move(trains)),
      routeFactory(std::move(routes)) {}

std::string ScheduleStorage::trainsPath() const { return dataDir + "/trains.txt"; }
std::string ScheduleStorage::stationsPath() const { return dataDir + "/stations.txt"; }
std::string ScheduleStorage::routesPath() const { return dataDir + "/routes.txt"; }

void ScheduleStorage::saveTrainsText(const TrainList& trains) const {
    File file(trainsPath());
    file.openWrite();
    file.writeAll<domain::Train>(trains.begin(), trains.end());
}

ScheduleStorage::TrainList ScheduleStorage::loadTrainsText() const {
    if (!File::exists(trainsPath())) return {};
    File file(trainsPath());
    file.openRead();
    return file.readAll<domain::Train>(trainFactory);
}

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

ScheduleStorage::RouteList ScheduleStorage::loadRoutesText(const TrainList& trains) const {
    if (!File::exists(routesPath())) return {};

    File file(routesPath());
    file.openRead();
    RouteList routes = file.readAll<domain::Route>(routeFactory);

    for (auto& route : routes) {
        domain::Train* found = nullptr;
        for (const auto& train : trains) {
            if (train->getId() == route->getPendingTrainId()) {
                found = train.get();
                break;
            }
        }
        if (!found) {
            throw core::StorageException(
                "Маршрут ссылается на несуществующий поезд ID " +
                    std::to_string(route->getPendingTrainId()),
                core::ErrorCode::NotFound, "ScheduleStorage::loadRoutesText");
        }
        route->bindTrain(found);
    }
    return routes;
}

} // namespace storage