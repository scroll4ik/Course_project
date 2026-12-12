// tests/routes_test.cpp
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <vector>

#include "core/exceptions/Exceptions.hpp"
#include "core/io/ConsoleEncoding.hpp"
#include "domain/routes/PassThroughRoute.hpp"
#include "domain/routes/StoppingRoute.hpp"
#include "domain/trains/FreightTrain.hpp"
#include "domain/trains/PassengerTrain.hpp"
#include "storage/BinaryFile.hpp"
#include "storage/ScheduleStorage.hpp"

using namespace domain;

static int failed = 0;
#define CHECK(cond) do { if (!(cond)) { ++failed; \
    std::cout << "FAIL: " #cond " (line " << __LINE__ << ")\n"; } } while (0)

std::unique_ptr<Train> makeTrain(int tag) {
    if (tag == static_cast<int>(PassengerTrain().kind())) {
        return std::make_unique<PassengerTrain>();
    }
    if (tag == static_cast<int>(FreightTrain().kind())) {
        return std::make_unique<FreightTrain>();
    }
    return nullptr;
}

std::unique_ptr<Route> makeRoute(int tag) {
    switch (static_cast<RouteKind>(tag)) {
        case RouteKind::Stopping:    return std::make_unique<StoppingRoute>();
        case RouteKind::PassThrough: return std::make_unique<PassThroughRoute>();
    }
    return nullptr;
}

int main() {
    core::io::setupUtf8Console();

    // 1. Создаём поезда и маршруты с указателями Train*
   auto t1 = std::make_unique<PassengerTrain>();
    t1->setId(101);
    t1->setName("Аллегро");
    t1->setSpeed(200);
    // если у PassengerTrain есть обязательные поля (например, число вагонов/мест),
    // задайте их здесь сеттерами или передайте всё в конструктор PassengerTrain(...)

    auto t2 = std::make_unique<FreightTrain>();
    t2->setId(202);
    t2->setName("Грузовой-1");
    t2->setSpeed(90);
    // аналогично для обязательных полей FreightTrain (например, грузоподъёмность)

    StoppingRoute sr(1, t1.get(), "Хельсинки", "Тампере", "2026-12-20", "08:30", 15.0, false, 0, 3);
    PassThroughRoute pr(2, t2.get(), "Хельсинки", "Турку", "2026-12-21", "14:15", 45.5, true, 200, 5);

    CHECK(sr.getTrain() == t1.get() && sr.getTrainId() == 101);
    CHECK(pr.getTrain() == t2.get() && pr.getTrainId() == 202);

    sr.printTableHeader(std::cout);
    std::cout << '\n' << sr << '\n';
    pr.printTableHeader(std::cout);
    std::cout << '\n' << pr << '\n';

    // 2. Учёт мест
    CHECK(pr.hasFreeSeats(200));
    pr.bookSeats(50);
    CHECK(pr.getFreeSeats() == 150);
    pr.releaseSeats(20);
    CHECK(pr.getFreeSeats() == 170);

    try { pr.bookSeats(171); CHECK(false); }
    catch (const core::AppException& ex) { CHECK(ex.getCode() == core::ErrorCode::NoFreeSeats); }

    CHECK(sr.hasFreeSeats(9999));
    sr.bookSeats(500);
    CHECK(sr.getFreeSeats() == 0);

    // 3. Валидация (nullptr, дата, время, совпадение станций)
    try { StoppingRoute noTrain(3, nullptr, "A", "B", "2026-12-20", "10:00", 10, true, 50, 2); CHECK(false); }
    catch (const core::ValidationException&) {}

    try { StoppingRoute badDate(3, t1.get(), "A", "B", "2026-02-30", "10:00", 10, true, 50, 2); CHECK(false); }
    catch (const core::ValidationException&) {}

    try { PassThroughRoute badTime(4, t2.get(), "A", "B", "2026-12-20", "25:00", 10, true, 50, 2); CHECK(false); }
    catch (const core::ValidationException&) {}

    try { StoppingRoute same(5, t1.get(), "Хельсинки", "Хельсинки", "2026-12-20", "10:00", 10, true, 50, 2); CHECK(false); }
    catch (const core::ValidationException&) {}

    // 4. Ввод из потока и привязка указателя
    std::istringstream in("10 101\nМосква\nСанкт-Петербург\n2026-12-25\n09:00\n3500.0\n1\n400\n4\n");
    PassThroughRoute parsed;
    in >> parsed;
    CHECK(parsed.getTrain() == nullptr && parsed.getPendingTrainId() == 101);
    parsed.bindTrain(t1.get());
    CHECK(parsed.getTrain() == t1.get() && parsed.getTrainId() == 101);

    // 5. Реальное сохранение (поезда в разные файлы, маршруты в один) и загрузка
    const std::string dataDir = "test_data";
    storage::ScheduleStorage store(dataDir, makeTrain, makeRoute);

    std::vector<std::unique_ptr<Train>> trains;
    trains.push_back(std::move(t1));
    trains.push_back(std::move(t2));

    std::vector<std::unique_ptr<Route>> routes;
    routes.push_back(std::make_unique<StoppingRoute>(sr));
    routes.push_back(std::make_unique<PassThroughRoute>(pr));

    store.saveTrainsText(trains);
    store.saveRoutesText(routes);

    auto loadedTrains = store.loadTrainsText();
    auto loadedRoutes = store.loadRoutesText(loadedTrains);

    CHECK(loadedTrains.size() == 2);
    CHECK(loadedRoutes.size() == 2);
    CHECK(loadedRoutes[0]->getTrain() != nullptr);
    CHECK(loadedRoutes[1]->getTrain() != nullptr);
    CHECK(loadedRoutes[0]->getTrain()->getId() == 101);
    CHECK(loadedRoutes[1]->getTrain()->getId() == 202);
    CHECK(loadedRoutes[1]->getFreeSeats() == 170);

    std::cout << "\nЗагружено маршрутов из " << dataDir << "/routes.txt (" << loadedRoutes.size() << "):\n";
    for (const auto& r : loadedRoutes) {
        if (r->kind() == RouteKind::Stopping) {
            std::cout << static_cast<const StoppingRoute&>(*r) << '\n';
        } else {
            std::cout << static_cast<const PassThroughRoute&>(*r) << '\n';
        }
    }

    // 6. Повреждённый (обрезанный) бинарный файл -> FileCorrupted через requireStream
    {
        std::ofstream broken("routes_broken.bin", std::ios::binary | std::ios::trunc);
        const int tag = static_cast<int>(RouteKind::Stopping);
        broken.write(reinterpret_cast<const char*>(&tag), sizeof tag);
        const int partialId = 1;
        broken.write(reinterpret_cast<const char*>(&partialId), sizeof partialId);
        broken.close();

        storage::BinaryFile<Route> bf("routes_broken.bin", makeRoute);
        bf.openRead();
        try {
            auto bad = bf.readAll();
            CHECK(false);
        } catch (const core::FileException& ex) {
            CHECK(ex.getCode() == core::ErrorCode::FileCorrupted);
        }
        std::remove("routes_broken.bin");
    }

    std::cout << (failed == 0 ? "\nALL OK\n" : "\nTESTS FAILED\n");
    return failed == 0 ? 0 : 1;
}