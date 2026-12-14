// src/app/Data.cpp
#include "app/Data.hpp"

#include <iostream>
#include <memory>
#include <vector>

#include "domain/users/Admin.hpp"

namespace app {

int nextUserId(const PersonList& users) {
    int maxId = 0;
    for (const auto& u : users) maxId = std::max(maxId, u->getId());
    return maxId + 1;
}

void rebindRoutes(Data& d) {
    for (auto& r : d.routes) {
        std::vector<domain::Station*> list;
        for (int id : r->getPendingStationIds()) {
            if (domain::Station* s = findById(d.stations, id)) list.push_back(s);
        }
        if (list.size() == r->getPendingStationIds().size()) r->bindStations(list);
    }
}

void ensureDefaultAdmin(Data& d) {
    const bool hasAdmin = std::any_of(d.users.begin(), d.users.end(),
        [](const auto& u) { return u->role() == domain::PersonRole::Admin; });
    if (hasAdmin) return;
    d.users.push_back(std::make_unique<domain::Admin>(nextUserId(d.users), "Администратор", "admin", "admin"));
    std::cout << "Создан администратор по умолчанию: логин admin, пароль admin.\n";
}

} // namespace app
