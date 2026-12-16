// include/app/ScheduleManager.hpp
#pragma once

#include <cstddef>
#include <ctime>
#include <iomanip>
#include <limits>
#include <memory>
#include <sstream>
#include <string>

#include "app/ActionLog.hpp"
#include "core/time/SimulationClock.hpp"
#include "domain/Collections.hpp"
#include "domain/users/Client.hpp"
#include "storage/ScheduleStorage.hpp"

namespace app {

// Отобранные рейсы: кольцо указателей, сами рейсы остаются в менеджере
using RouteView = core::CircularList<const domain::Route*>;

enum class SortMode { ByDeparture = 1, ByPrice = 2, ByFreeSeats = 3 };

// 0 или пустая строка - параметр не задан
struct RouteFilter {
    std::string from;      // название станции отправления
    std::string to;        // название станции прибытия
    std::string date;      // ГГГГ-ММ-ДД
    std::string timeFrom;  // ЧЧ:ММ
    int minFreeSeats = 0;
    core::io::Money maxPrice = 0;
    int kind = 0;  // 1..6 = RouteKind
};

// Единый менеджер: хранит все данные и модельные часы, ищет, продаёт билеты и откатывает действия.
// Ввода с клавиатуры и печати здесь нет - кроме вызова виртуального Route::edit().
class ScheduleManager {
public:
    explicit ScheduleManager(std::string dataDir);

    // ---------- Файлы ----------
    void reloadAll();  // читает всё во временные коллекции; при ошибке состояние и журнал не меняются
    void saveAll() const;
    bool ensureDefaultAdmin();  // true, если администратор был создан

    // ---------- Вход ----------
    template <typename Role>
    Role* authenticate(const std::string& login, const std::string& password) const {
        for (const auto& person : people) {
            if (person->getLogin() == login && person->checkPassword(password)) {
                return dynamic_cast<Role*>(person.get());
            }
        }
        return nullptr;
    }

    // ---------- Пользователи ----------
    int nextPersonId() const;
    bool loginTaken(const std::string& login) const;
    domain::Person* findPerson(int id) const;
    void addPerson(std::unique_ptr<domain::Person> person);
    void removePerson(int id, int selfId);  // клиента с билетами удалить нельзя

    // ---------- Рейсы ----------
    domain::Route* findRoute(int id) const;
    void addRoute(std::unique_ptr<domain::Route> route);
    void removeRoute(int id);  // рейс с проданными билетами удалить нельзя
    // Вызывает виртуальный edit() рейса и пишет в журнал только состоявшуюся правку
    bool editRoute(int id);

    // ---------- Модельное время ----------
    std::time_t now() const noexcept { return clock.now(); }
    std::string clockText() const { return clock.toString(); }
    void advanceTime(int minutes, int days);
    void setTime(std::time_t moment);
    // Единое правило для рейсов, билетов и покупки: активен, пока now <= отправления
    bool isActive(const domain::Route& route) const noexcept { return now() <= route.getDeparture(); }

    // ---------- Поиск и сортировка (только активные рейсы) ----------
    RouteView findRoutes(const RouteFilter& filter, SortMode sortMode) const;
    RouteView upcomingRoutes(std::size_t limit) const;
    // Цена одного места участка, если заданы обе станции, иначе цена всего рейса
    core::io::Money priceFor(const domain::Route& route, const std::string& from, const std::string& to) const;

    // ---------- Билеты ----------
    // Возвращает списанную сумму; бросает исключение, если купить нельзя
    core::io::Money buyTicket(domain::Client& client, int routeId, const std::string& from,
                              const std::string& to, int count);

    // Клиент возвращает свой билет: деньги и места возвращаются, билет удаляется.
    // Вернуть можно только билет на рейс, который ещё не отправился. Возвращает сумму возврата
    core::io::Money cancelTicket(domain::Client& client, int ticketId);

    // ---------- Отмена ----------
    bool undoLast();
    const ActionLog& getJournal() const noexcept { return journal; }

    // ---------- Только чтение для вывода ----------
    const domain::PersonRing& getPeople() const noexcept { return people; }
    const domain::RouteRings& getRoutes() const noexcept { return routes; }

private:
    std::unique_ptr<domain::Route>* slotOf(int routeId);
    std::unique_ptr<domain::Route> takeRoute(int routeId);
    bool hasTickets(int routeId) const;
    void syncTickets(const domain::Route& route);
    int nextTicketId() const;

    void revert(const RouteRecord& record);
    void revert(const BuyTicketRecord& record);
    void revert(const AdvanceTimeRecord& record);

    storage::ScheduleStorage storage;
    domain::PersonRing people;
    domain::RouteRings routes;
    core::time::SimulationClock clock;
    ActionLog journal{10};
};

// Текст объекта в формате файлов данных (снимок для журнала); double без потери точности
template <typename T>
std::string snapshotOf(const T& item) {
    std::ostringstream out;
    out << std::setprecision(std::numeric_limits<double>::max_digits10);
    item.writeText(out);
    out << '\n';
    return out.str();
}

} // namespace app
