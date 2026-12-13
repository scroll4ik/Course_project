#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "domain/routes/Route.hpp"
#include "domain/stations/Station.hpp"
#include "domain/trains/Train.hpp"

namespace storage {

class ScheduleStorage {
public:
    using TrainList = std::vector<std::unique_ptr<domain::Train>>;
    using StationList = std::vector<std::unique_ptr<domain::Station>>;
    using RouteList = std::vector<std::unique_ptr<domain::Route>>;

    using TrainFactory = std::function<std::unique_ptr<domain::Train>(int)>;
    using StationFactory = std::function<std::unique_ptr<domain::Station>(int)>;
    using RouteFactory = std::function<std::unique_ptr<domain::Route>(int)>;

    ScheduleStorage(std::string dataDir, TrainFactory trainFactory, RouteFactory routeFactory);

    void saveTrainsText(const TrainList& trains) const;
    TrainList loadTrainsText() const;

    void saveStationsText(const StationList& stations) const;
    StationList loadStationsText(StationFactory factory) const;

    void saveRoutesText(const RouteList& routes) const;
    // Поезда нужны, чтобы привязать каждый маршрут к объекту Train по ID
    RouteList loadRoutesText(const TrainList& trains) const;

private:
    std::string trainsPath() const;
    std::string stationsPath() const;
    std::string routesPath() const;

    std::string dataDir;
    TrainFactory trainFactory;
    RouteFactory routeFactory;
};

} // namespace storage