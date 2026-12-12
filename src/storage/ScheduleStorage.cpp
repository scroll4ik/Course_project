// src/storage/ScheduleStorage.cpp
#include "storage/ScheduleStorage.hpp"

#include <filesystem>
#include <unordered_map>

#include "core/exceptions/Exceptions.hpp"
#include "storage/TextFile.hpp"

namespace storage {

namespace fs = std::filesystem;

ScheduleStorage::ScheduleStorage(std::string dataDir,
                                 TrainFactory trainFactory,
                                 RouteFactory routeFactory)
    : dataDir(std::move(dataDir)),
      trainFactory(std::move(trainFactory)),
      routeFactory(std::move(routeFactory)) {}

std::string ScheduleStorage::trainFilePath(int kindTag) const {
    return dataDir + "/trains_type_" + std::to_string(kindTag) + ".txt";
}

std::string ScheduleStorage::routeFilePath() const {
    return dataDir + "/routes.txt";
}

void ScheduleStorage::saveTrainsText(
    const std::vector<std::unique_ptr<domain::Train>>& trains) const {
    fs::create_directories(dataDir);

    std::unordered_map<int, std::vector<const domain::Train*>> grouped;
    for (const auto& t : trains) {
        grouped[static_cast<int>(t->kind())].push_back(t.get());
    }

    for (const auto& [tag, list] : grouped) {
        TextFile<domain::Train> file(trainFilePath(tag), trainFactory);
        file.openWrite();
        for (const auto* t : list) {
            file << *t;
        }
        file.close();
    }
}

std::vector<std::unique_ptr<domain::Train>> ScheduleStorage::loadTrainsText() const {
    std::vector<std::unique_ptr<domain::Train>> result;
    for (int tag = 1; tag <= 10; ++tag) {
        const std::string path = trainFilePath(tag);
        if (!fs::exists(path)) continue;

        TextFile<domain::Train> file(path, trainFactory);
        file.openRead();
        auto part = file.readAll();
        file.close();

        for (auto& t : part) result.push_back(std::move(t));
    }
    return result;
}

void ScheduleStorage::saveRoutesText(
    const std::vector<std::unique_ptr<domain::Route>>& routes) const {
    fs::create_directories(dataDir);
    TextFile<domain::Route> file(routeFilePath(), routeFactory);
    file.openWrite();
    file.writeAll(routes.begin(), routes.end());
    file.close();
}

std::vector<std::unique_ptr<domain::Route>> ScheduleStorage::loadRoutesText(
    const std::vector<std::unique_ptr<domain::Train>>& trains) const {
    std::unordered_map<int, domain::Train*> index;
    for (const auto& t : trains) {
        index[t->getId()] = t.get();
    }

    TextFile<domain::Route> file(routeFilePath(), routeFactory);
    file.openRead();
    auto routes = file.readAll();
    file.close();

    for (auto& r : routes) {
        auto it = index.find(r->getPendingTrainId());
        if (it == index.end()) {
            throw core::StorageException("Поезд для маршрута не найден среди загруженных",
                                         core::ErrorCode::NotFound, "ScheduleStorage::loadRoutesText");
        }
        r->bindTrain(it->second);
    }
    return routes;
}

} // namespace storage