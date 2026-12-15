// include/app/Data.hpp
#pragma once

#include <algorithm>

#include "app/ActionLog.hpp"
#include "storage/ScheduleStorage.hpp"

namespace app {

using StationList = storage::ScheduleStorage::StationList;
using RouteList = storage::ScheduleStorage::RouteList;
using PersonList = storage::ScheduleStorage::PersonList;

// Все данные программы: загружаются в main и передаются в меню ролей
struct Data {
    StationList stations;
    RouteList routes;
    PersonList users;
    ActionLog journal{10};  // журнал для отмены действий администратора
};

template <typename List>
auto* findById(const List& list, int id) {
    for (const auto& item : list) {
        if (item->getId() == id) return item.get();
    }
    return static_cast<decltype(list.front().get())>(nullptr);
}

template <typename List>
auto findIterator(List& list, int id) {
    return std::find_if(list.begin(), list.end(),
                        [id](const auto& item) { return item->getId() == id; });
}

int nextUserId(const PersonList& users);
void rebindRoutes(Data& d);         // восстановить указатели рейсов на станции по ID
void ensureDefaultAdmin(Data& d);   // если администратора нет, создать admin/admin

} // namespace app
