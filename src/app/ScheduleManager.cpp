// src/app/ScheduleManager.cpp
#include "app/ScheduleManager.hpp"

#include <algorithm>
#include <set>
#include <utility>
#include <variant>

#include "core/containers/CircularListAlgorithms.hpp"
#include "core/exceptions/Exceptions.hpp"
#include "domain/Factories.hpp"
#include "domain/users/Admin.hpp"

namespace app {

using namespace domain;
using core::io::Money;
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

// Новый объект из снимка: если чтение упадёт, текущий объект не тронут
std::unique_ptr<Route> restoreRoute(int tag, const std::string& snapshot) {
    auto route = makeRoute(tag);
    std::istringstream in(snapshot);
    route->readText(in);
    return route;
}

core::ValidationException invalid(const std::string& message, const char* field) {
    return core::ValidationException(message, core::ErrorCode::ValueOutOfRange, field);
}

core::StorageException notFound(const char* message, const char* field) {
    return core::StorageException(message, core::ErrorCode::NotFound, field);
}

core::StorageException conflict(const std::string& message) {
    return core::StorageException("Конфликт данных: " + message, core::ErrorCode::DuplicateEntity,
                                  "ScheduleManager::reloadAll");
}

} // namespace

ScheduleManager::ScheduleManager(std::string dataDir) : storage(std::move(dataDir)) {}

// ---------- Файлы ----------

void ScheduleManager::reloadAll() {
    // Всё читаем во временные коллекции и проверяем; подменяем только после успеха
    PersonRing newPeople;
    RouteRings newRoutes;
    storage.loadPersons(newPeople);
    for (const RouteKind kind : kAllRouteKinds) storage.loadRoutes(kind, newRoutes[ringIndex(kind)]);

    std::set<int> routeIds;
    for (const auto& ring : newRoutes) {
        for (const auto& route : ring) {
            if (!routeIds.insert(route->getId()).second) {
                throw conflict("ID рейса " + std::to_string(route->getId()) + " встречается дважды");
            }
        }
    }
    std::set<int> personIds;
    std::set<std::string> logins;
    for (const auto& person : newPeople) {
        if (!personIds.insert(person->getId()).second) {
            throw conflict("ID пользователя " + std::to_string(person->getId()) + " встречается дважды");
        }
        if (!logins.insert(person->getLogin()).second) {
            throw conflict("логин " + person->getLogin() + " встречается дважды");
        }
    }
    std::set<int> ticketIds;
    for (auto& [clientId, ticket] : storage.loadTickets()) {
        auto* owner = dynamic_cast<Client*>(findIn(newPeople, clientId));
        if (!owner) throw conflict("у билета " + std::to_string(ticket.id) + " нет клиента " + std::to_string(clientId));
        if (!routeIds.count(ticket.routeId)) {
            throw conflict("у билета " + std::to_string(ticket.id) + " нет рейса " + std::to_string(ticket.routeId));
        }
        if (!ticketIds.insert(ticket.id).second) {
            throw conflict("ID билета " + std::to_string(ticket.id) + " встречается дважды");
        }
        owner->tickets.push_back(ticket);
    }
    std::time_t newNow = clock.now();
    storage.loadClock(newNow);

    routes = std::move(newRoutes);
    people = std::move(newPeople);
    clock.set(newNow);
    journal.clear();
}

void ScheduleManager::saveAll() const {
    storage.savePersons(people);
    for (const RouteKind kind : kAllRouteKinds) storage.saveRoutes(kind, routes[ringIndex(kind)]);
    storage.saveTickets(people);
    storage.saveClock(clock.now());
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
    const auto* client = dynamic_cast<const Client*>(findPerson(id));
    if (client && !client->tickets.empty()) {
        throw invalid("У клиента есть билеты - удалить его нельзя", "Person::id");
    }
    if (!takeFrom(people, id)) throw notFound("Пользователь не найден", "Person::id");
}

// ---------- Рейсы ----------

Route* ScheduleManager::findRoute(int id) const {
    for (const auto& ring : routes) {
        if (Route* route = findIn(ring, id)) return route;
    }
    return nullptr;
}

std::unique_ptr<Route>* ScheduleManager::slotOf(int id) {
    for (auto& ring : routes) {
        for (auto& route : ring) {
            if (route->getId() == id) return &route;
        }
    }
    return nullptr;
}

std::unique_ptr<Route> ScheduleManager::takeRoute(int id) {
    for (auto& ring : routes) {
        if (auto route = takeFrom(ring, id)) return route;
    }
    return nullptr;
}

bool ScheduleManager::hasTickets(int routeId) const {
    for (const auto& person : people) {
        if (const auto* client = dynamic_cast<const Client*>(person.get())) {
            for (const auto& ticket : client->tickets) {
                if (ticket.routeId == routeId) return true;
            }
        }
    }
    return false;
}

// Срок действия билетов = время отправления рейса
void ScheduleManager::syncTickets(const Route& route) {
    for (auto& person : people) {
        if (auto* client = dynamic_cast<Client*>(person.get())) {
            for (auto& ticket : client->tickets) {
                if (ticket.routeId == route.getId()) ticket.validUntil = route.getDeparture();
            }
        }
    }
}

void ScheduleManager::addRoute(std::unique_ptr<Route> route) {
    if (findRoute(route->getId())) throw invalid("Рейс с таким ID уже существует", "Route::id");
    journal.push(RouteRecord{Operation::Add, route->getId(), static_cast<int>(route->kind()), ""});
    routes[ringIndex(route->kind())].insert(std::move(route));
}

void ScheduleManager::removeRoute(int id) {
    const Route* route = findRoute(id);
    if (!route) throw notFound("Рейс не найден", "Route::id");
    if (hasTickets(id)) throw invalid("На рейс проданы билеты - удалить его нельзя", "Route::id");
    journal.push(RouteRecord{Operation::Remove, id, static_cast<int>(route->kind()), snapshotOf(*route)});
    takeRoute(id);
}

bool ScheduleManager::editRoute(int id) {
    std::unique_ptr<Route>* slot = slotOf(id);
    if (!slot) throw notFound("Рейс не найден", "Route::id");
    Route& route = **slot;
    const int tag = static_cast<int>(route.kind());
    const std::string before = snapshotOf(route);
    try {
        route.edit();  // виртуальный вызов: каждый вид рейса правит свои поля
        for (const auto& person : people) {  // проданные участки должны остаться в маршруте
            const auto* client = dynamic_cast<const Client*>(person.get());
            if (!client) continue;
            for (const auto& ticket : client->tickets) {
                if (ticket.routeId == id && !route.connects(ticket.from, ticket.to)) {
                    throw invalid("Есть билет на участок " + ticket.from + " - " + ticket.to +
                                  ", станции так менять нельзя", "Route::stations");
                }
            }
        }
    } catch (...) {
        *slot = restoreRoute(tag, before);  // свежий объект из снимка «до»
        throw;
    }
    if (snapshotOf(route) == before) return false;
    journal.push(RouteRecord{Operation::Edit, id, tag, before});
    syncTickets(route);
    return true;
}

// ---------- Модельное время ----------

std::time_t ScheduleManager::now() const noexcept { return clock.now(); }
std::string ScheduleManager::clockText() const { return clock.toString(); }
bool ScheduleManager::isActive(const Route& route) const noexcept { return now() <= route.getDeparture(); }
const ActionLog& ScheduleManager::getJournal() const noexcept { return journal; }
const PersonRing& ScheduleManager::getPeople() const noexcept { return people; }
const RouteRings& ScheduleManager::getRoutes() const noexcept { return routes; }

void ScheduleManager::advanceTime(int minutes, int days) {
    const std::time_t previous = clock.now();
    const std::time_t next = core::time::addCalendar(previous, minutes, days);
    journal.push(AdvanceTimeRecord{previous});
    clock.set(next);
}

void ScheduleManager::setTime(std::time_t moment) {
    journal.push(AdvanceTimeRecord{clock.now()});
    clock.set(moment);
}

// ---------- Поиск и сортировка ----------

Money ScheduleManager::priceFor(const Route& route, const std::string& from, const std::string& to) const {
    if (from.empty() || to.empty()) return route.fullPrice();
    return route.priceBetween(from, to);
}

RouteView ScheduleManager::findRoutes(const RouteFilter& f, SortMode sortMode) const {
    auto matches = [this, &f](const Route& r) {
        if (!isActive(r)) return false;  // ушедшие рейсы скрыты из расписания
        if (!f.from.empty() && !f.to.empty()) {
            if (!r.connects(f.from, f.to)) return false;
        } else if (!f.from.empty() || !f.to.empty()) {
            const std::string& name = f.from.empty() ? f.to : f.from;
            const auto& names = r.getStationNames();
            if (std::find(names.begin(), names.end(), name) == names.end()) return false;
        }
        if (!f.date.empty() && core::time::formatDate(r.getDeparture()) != f.date) return false;
        if (!f.timeFrom.empty() && core::time::formatTime(r.getDeparture()) < f.timeFrom) return false;
        if (f.minFreeSeats > 0 && !r.hasFreeSeats(f.minFreeSeats)) return false;
        if (f.maxPrice > 0 && priceFor(r, f.from, f.to) > f.maxPrice) return false;
        return true;
    };

    // Один проход: все кольца или только кольцо выбранного вида
    RouteView view;
    for (const RouteKind kind : kAllRouteKinds) {
        if (f.kind != 0 && static_cast<int>(kind) != f.kind) continue;
        for (const auto& route : routes[ringIndex(kind)]) {
            if (matches(*route)) view.insert(route.get());
        }
    }
    view.rotateNext();  // курсор на первом добавленном

    Algorithms::sort(view, [this, &f, sortMode](const Route* a, const Route* b) {
        if (sortMode == SortMode::ByPrice) {
            const Money pa = priceFor(*a, f.from, f.to);
            const Money pb = priceFor(*b, f.from, f.to);
            if (pa != pb) return pa < pb;
        }
        if (sortMode == SortMode::ByFreeSeats && a->getFreeSeats() != b->getFreeSeats()) {
            return a->getFreeSeats() > b->getFreeSeats();
        }
        return a->getDeparture() < b->getDeparture();
    });
    return view;
}

RouteView ScheduleManager::upcomingRoutes(std::size_t limit) const {
    RouteView result;
    for (const Route* r : findRoutes(RouteFilter{}, SortMode::ByDeparture)) {
        if (result.size() == limit) break;
        result.insert(r);
    }
    result.rotateNext();
    return result;
}

// ---------- Билеты ----------

int ScheduleManager::nextTicketId() const {
    int maxId = 0;
    for (const auto& person : people) {
        if (const auto* client = dynamic_cast<const Client*>(person.get())) {
            for (const auto& ticket : client->tickets) maxId = std::max(maxId, ticket.id);
        }
    }
    return maxId + 1;
}

Money ScheduleManager::buyTicket(Client& client, int routeId, const std::string& from, const std::string& to,
                                 int count) {
    if (count <= 0) throw invalid("Количество мест должно быть больше нуля", "ScheduleManager::buyTicket");
    Route* route = findRoute(routeId);
    if (!route) throw notFound("Рейс не найден", "Route::id");
    if (!isActive(*route)) {
        throw core::StorageException("Рейс уже отправился", core::ErrorCode::BookingFailed,
                                     "ScheduleManager::buyTicket");
    }
    if (!route->connects(from, to)) {
        throw core::StorageException("Этот рейс не везёт между выбранными станциями",
                                     core::ErrorCode::BookingFailed, "ScheduleManager::buyTicket");
    }
    if (!route->hasFreeSeats(count)) {
        throw core::StorageException("Недостаточно свободных мест", core::ErrorCode::NoFreeSeats,
                                     "ScheduleManager::buyTicket");
    }
    const Money total = priceFor(*route, from, to) * count;
    if (client.getBalance() < total) {
        throw core::StorageException("Недостаточно средств на балансе", core::ErrorCode::BookingFailed,
                                     "ScheduleManager::buyTicket");
    }

    // Билет и запись журнала готовятся до изменения состояния
    const Ticket ticket{nextTicketId(), routeId, now(), route->getDeparture(), from, to, count, total};
    client.tickets.push_back(ticket);
    try {
        journal.push(BuyTicketRecord{client.getId(), routeId, ticket.id});
    } catch (...) {
        client.tickets.pop_back();
        throw;
    }
    // Дальше исключений нет: сумма и места уже проверены
    client.setBalance(client.getBalance() - total);
    route->bookSeats(count);
    return total;
}

core::io::Money ScheduleManager::cancelTicket(Client& client, int ticketId) {
    auto it = std::find_if(client.tickets.begin(), client.tickets.end(),
                           [ticketId](const Ticket& t) { return t.id == ticketId; });
    if (it == client.tickets.end()) throw notFound("Билет не найден", "Ticket::id");
    if (!it->isActive(now())) {
        throw core::StorageException("Рейс уже отправился, билет вернуть нельзя",
                                     core::ErrorCode::BookingFailed, "ScheduleManager::cancelTicket");
    }
    const Money refund = it->paid;
    if (Route* route = findRoute(it->routeId)) route->releaseSeats(it->seats);
    client.setBalance(client.getBalance() + refund);
    client.tickets.erase(it);
    return refund;
}

// ---------- Отмена ----------

void ScheduleManager::revert(const RouteRecord& record) {
    switch (record.operation) {
        case Operation::Add:
            takeRoute(record.id);
            break;
        case Operation::Remove: {
            auto route = restoreRoute(record.tag, record.snapshot);
            routes[ringIndex(route->kind())].insert(std::move(route));
            break;
        }
        case Operation::Edit:
            if (auto* slot = slotOf(record.id)) {
                *slot = restoreRoute(record.tag, record.snapshot);
                syncTickets(**slot);  // вернуть и срок действия билетов
            }
            break;
    }
}

void ScheduleManager::revert(const BuyTicketRecord& record) {
    auto* client = dynamic_cast<Client*>(findPerson(record.clientId));
    if (!client) throw notFound("Клиент покупки не найден", "BuyTicketRecord::clientId");
    auto it = std::find_if(client->tickets.begin(), client->tickets.end(),
                           [&](const Ticket& t) { return t.id == record.ticketId; });
    if (it == client->tickets.end()) return;  // билет уже возвращён клиентом: откатывать нечего
    if (Route* route = findRoute(record.routeId)) route->releaseSeats(it->seats);
    client->setBalance(client->getBalance() + it->paid);
    client->tickets.erase(it);
}

void ScheduleManager::revert(const AdvanceTimeRecord& record) { clock.set(record.previous); }

bool ScheduleManager::undoLast() {
    if (journal.empty()) return false;
    // Сначала откат по последней записи, удаление записи - только после успеха
    std::visit([this](const auto& record) { revert(record); }, journal.peek());
    journal.pop();
    return true;
}

} // namespace app
