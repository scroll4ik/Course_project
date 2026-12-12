// include/storage/ScheduleStorage.hpp
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "domain/routes/Route.hpp"
#include "domain/trains/Train.hpp"

namespace storage {

class ScheduleStorage {
public:
    using TrainFactory = std::function<std::unique_ptr<domain::Train>(int)>;
    using RouteFactory = std::function<std::unique_ptr<domain::Route>(int)>;

    ScheduleStorage(std::string dataDir, TrainFactory trainFactory, RouteFactory routeFactory);

    void saveTrainsText(const std::vector<std::unique_ptr<domain::Train>>& trains) const;
    std::vector<std::unique_ptr<domain::Train>> loadTrainsText() const;

    void saveRoutesText(const std::vector<std::unique_ptr<domain::Route>>& routes) const;
    std::vector<std::unique_ptr<domain::Route>> loadRoutesText(
        const std::vector<std::unique_ptr<domain::Train>>& trains) const;

private:
    std::string trainFilePath(int kindTag) const;
    std::string routeFilePath() const;

    std::string dataDir;
    TrainFactory trainFactory;
    RouteFactory routeFactory;
};

} // namespace storage