// include/storage/ScheduleStorage.hpp
#pragma once

#include <string>

#include "domain/Collections.hpp"

namespace storage {

// Файлы данных: users.txt и по одному файлу на каждый вид рейса (routes_*.txt)
class ScheduleStorage {
public:
    explicit ScheduleStorage(std::string dataDir);

    void savePersons(const domain::PersonRing& persons) const;
    void loadPersons(domain::PersonRing& persons) const;

    // Сохраняет из общего кольца только рейсы вида kind
    void saveRoutes(domain::RouteKind kind, const domain::RouteRing& routes) const;
    // Дописывает в кольцо рейсы вида kind
    void loadRoutes(domain::RouteKind kind, domain::RouteRing& routes) const;

private:
    std::string personsPath() const;
    std::string routesPath(domain::RouteKind kind) const;

    std::string dataDir;
};

} // namespace storage
