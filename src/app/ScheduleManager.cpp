// src/app/ScheduleManager.cpp
#include "app/ScheduleManager.hpp"

#include <algorithm>
#include <sstream>
#include <utility>
#include <vector>

#include "core/containers/CircularListAlgorithms.hpp"
#include "core/exceptions/Exceptions.hpp"
#include "domain/Factories.hpp"
#include "domain/users/Admin.hpp"

namespace app {

using namespace domain;
using Algorithms = core::CircularListAlgorithms;

namespace {

template <typename Ring>
auto* findIn(const Ring& ring, int id) {
    for (const auto& item : ring) {
        if (item->getId() == id) return item.get();
    }
    return static_cast<typename Ring::value_type::pointer>(nullptr);
}

// Вынимает элемент из кольца: курсор ставится на него и он удаляется
template <typename Ring>
typename Ring::value_type takeFrom(Ring& ring, int id) {
    std::size_t index = 0;
    for (const auto& item : ring) {
        if (item->getId() == id) break;
        ++index;
    }
    if (index == ring.size()) return {};
    ring.rotateNext(index);
    return ring.removeCurrent();
}

template <typename T>
void restoreFrom(T& item, const std::string& snapshot) {
    std::istringstream in(snapshot);
    item.readText(in);
}

template <typename Ring, typename Factory>
void revert(Ring& ring, const LogRecord& record, Factory make) {
    switch (record.operation) {
        case Operation::Add:
            takeFrom(ring, record.id);
            break;
        case Operation::Remove: {
            auto item = make(record.tag);
            restoreFrom(*item, record.snapshot);
            ring.insert(std::move(item));
            break;
        }
        case Operation::Edit:
            if (auto* item = findIn(ring, record.id)) restoreFrom(*item, record.snapshot);
            break;
    }
}

core::ValidationException invalid(const std::string& message, const char* field) {
    return core::ValidationException(message, core::ErrorCode::ValueOutOfRange, field);
}

} // namespace

ScheduleManager::ScheduleManager(std::string dataDir) : storage(std::move(dataDir)) {}

// ---------- Файлы ----------

void ScheduleManager::loadPersons() { storage.loadPersons(people); }
void ScheduleManager::loadRoutes(RouteKind kind) { storage.loadRoutes(kind, routes); }

void ScheduleManager::reloadAll() {
    // Сначала читаем во временные кольца: при ошибке текущие данные не теряются
    PersonRing newPeople;
    RouteRing newRoutes;
    storage.loadPersons(newPeople);
    for (const RouteKind kind : kAllRouteKinds) storage.loadRoutes(kind, newRoutes);

    routes = std::move(newRoutes);
    people = std::move(newPeople);
    journal.clear();
}

void ScheduleManager::saveAll() const {
    storage.savePersons(people);
    for (const RouteKind kind : kAllRouteKinds) storage.saveRoutes(kind, routes);
}

bool ScheduleManager::ensureDefaultAdmin() {
    for (const auto& person : people) {
        if (person->role() == PersonRole::Admin) return false;
    }
    people.insert(std::make_unique<Admin>(nextPersonId(), "Администратор", "admin", "admin"));
    return true;
}

// ---------- Пользователи ----------

int ScheduleManager::nextPersonId() const {
    int maxId = 0;
    for (const auto& person : people) maxId = std::max(maxId, person->getId());
    return maxId + 1;
}

bool ScheduleManager::loginTaken(const std::string& login) const {
    for (const auto& person : people) {
        if (person->getLogin() == login) return true;
    }
    return false;
}

Person* ScheduleManager::findPerson(int id) const { return findIn(people, id); }

void ScheduleManager::addPerson(std::unique_ptr<Person> person) {
    if (loginTaken(person->getLogin())) throw invalid("Пользователь с таким логином уже существует", "Person::login");
    if (findPerson(person->getId())) throw invalid("Пользователь с таким ID уже существует", "Person::id");
    people.insert(std::move(person));
}

void ScheduleManager::removePerson(int id, int selfId) {
    if (id == selfId) throw invalid("Нельзя удалить самого себя", "Person::id");
    if (!takeFrom(people, id)) {
        throw core::StorageException("Пользователь не найден", core::ErrorCode::NotFound, "Person::id");
    }
}

// ---------- Рейсы ----------

Route* ScheduleManager::findRoute(int id) const { return findIn(routes, id); }

void ScheduleManager::addRoute(std::unique_ptr<Route> route) {
    if (findRoute(route->getId())) throw invalid("Рейс с таким ID уже существует", "Route::id");
    const int id = route->getId();
    routes.insert(std::move(route));
    journal.push({Operation::Add, id, 0, ""});
}

void ScheduleManager::removeRoute(int id) {
    const Route* route = findRoute(id);
    if (!route) throw core::StorageException("Рейс не найден", core::ErrorCode::NotFound, "Route::id");
    journal.push({Operation::Remove, id, static_cast<int>(route->kind()), snapshotOf(*route)});
    takeFrom(routes, id);
}

void ScheduleManager::recordEdit(int id, const std::string& beforeSnapshot) {
    journal.push({Operation::Edit, id, 0, beforeSnapshot});
}

// ---------- Поиск и сортировка ----------

double ScheduleManager::priceFor(const Route& route, const std::string& from, const std::string& to) const {
    if (from.empty() || to.empty()) return route.priceBetween(route.getOrigin(), route.getDestination());
    return route.priceBetween(from, to);
}

RouteView ScheduleManager::findRoutes(const RouteFilter& f, SortMode sortMode) const {
    RouteView all;
    for (const auto& route : routes) {
        const Route* ptr = route.get();
        all.insert(ptr);
    }

    RouteView view = Algorithms::filter(all, [this, &f](const Route* r) {
        if (!f.from.empty() && !f.to.empty()) {
            if (!r->connects(f.from, f.to)) return false;
        } else if (!f.from.empty() || !f.to.empty()) {
            const std::string& name = f.from.empty() ? f.to : f.from;
            const auto& names = r->getStationNames();
            if (std::find(names.begin(), names.end(), name) == names.end()) return false;
        }
        if (!f.date.empty() && r->getDepartureDate() != f.date) return false;
        if (!f.timeFrom.empty() && r->getDepartureTime() < f.timeFrom) return false;
        if (f.minFreeSeats > 0 && !r->hasFreeSeats(f.minFreeSeats)) return false;
        if (f.maxPrice > 0.0 && priceFor(*r, f.from, f.to) > f.maxPrice) return false;
        if (f.kind != 0 && static_cast<int>(r->kind()) != f.kind) return false;
        return true;
    });

    Algorithms::sort(view, [this, &f, sortMode](const Route* a, const Route* b) {
        if (sortMode == SortMode::ByPrice) {
            const double pa = priceFor(*a, f.from, f.to);
            const double pb = priceFor(*b, f.from, f.to);
            if (pa != pb) return pa < pb;
        }
        if (sortMode == SortMode::ByFreeSeats && a->getFreeSeats() != b->getFreeSeats()) {
            return a->getFreeSeats() > b->getFreeSeats();
        }
        if (a->getDepartureDate() != b->getDepartureDate()) return a->getDepartureDate() < b->getDepartureDate();
        return a->getDepartureTime() < b->getDepartureTime();
    });
    return view;
}

RouteView ScheduleManager::upcomingRoutes(const std::string& date, const std::string& time,
                                          std::size_t limit) const {
    RouteFilter f;
    RouteView sorted = findRoutes(f, SortMode::ByDeparture);
    RouteView result;
    for (const Route* r : sorted) {
        if (result.size() == limit) break;
        const bool later = r->getDepartureDate() > date ||
                           (r->getDepartureDate() == date && r->getDepartureTime() >= time);
        if (later) result.insert(r);
    }
    result.rotateNext();  // курсор на первом добавленном, чтобы обход шёл по возрастанию
    return result;
}

// ---------- Билеты ----------

double ScheduleManager::buyTicket(Client& client, int routeId, const std::string& from, const std::string& to,
                                  int count) {
    Route* route = findRoute(routeId);
    if (!route) throw core::StorageException("Рейс не найден", core::ErrorCode::NotFound, "Route::id");
    if (!route->connects(from, to)) {
        throw core::StorageException("Этот рейс не везёт между выбранными станциями",
                                     core::ErrorCode::BookingFailed, "ScheduleManager::buyTicket");
    }
    if (!route->hasFreeSeats(count)) {
        throw core::StorageException("Недостаточно свободных мест", core::ErrorCode::NoFreeSeats,
                                     "ScheduleManager::buyTicket");
    }
    const double total = priceFor(*route, from, to) * count;
    if (client.getBalance() < total) {
        throw core::StorageException("Недостаточно средств на балансе", core::ErrorCode::BookingFailed,
                                     "ScheduleManager::buyTicket");
    }
    route->bookSeats(count);
    client.setBalance(client.getBalance() - total);
    journal.clear();  // откат правки рейса вернул бы старое число свободных мест
    return total;
}

// ---------- Отмена ----------

bool ScheduleManager::undoLast() {
    if (journal.empty()) return false;
    const LogRecord record = journal.pop();
    revert(routes, record, makeRoute);
    return true;
}

} // namespace app
