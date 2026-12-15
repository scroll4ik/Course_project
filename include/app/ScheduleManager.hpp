// include/app/ScheduleManager.hpp
#pragma once

#include <cstddef>
#include <memory>
#include <string>

#include "app/ActionLog.hpp"
#include "domain/Collections.hpp"
#include "domain/users/Client.hpp"
#include "storage/ScheduleStorage.hpp"

namespace app {

// Отобранные рейсы: кольцо указателей, сами рейсы остаются в менеджере
using RouteView = core::CircularList<const domain::Route*>;

enum class SortMode { ByDeparture = 1, ByPrice = 2, ByFreeSeats = 3 };

// 0 или пустая строка - параметр не задан
struct RouteFilter {
    std::string from;   // название станции отправления
    std::string to;     // название станции прибытия
    std::string date;
    std::string timeFrom;
    int minFreeSeats = 0;
    double maxPrice = 0.0;
    int kind = 0;  // 1..6 = RouteKind
};

// Единый менеджер: хранит все данные, ищет, сортирует, продаёт билеты и откатывает действия.
// Ввода с клавиатуры и печати здесь нет - этим занимается ui.
class ScheduleManager {
public:
    explicit ScheduleManager(std::string dataDir);

    // ---------- Файлы ----------
    void loadPersons();
    void loadRoutes(domain::RouteKind kind);
    void reloadAll();                          // заново прочитать все файлы
    void saveAll() const;
    bool ensureDefaultAdmin();                 // true, если администратор был создан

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
    void removePerson(int id, int selfId);

    // ---------- Рейсы ----------
    domain::Route* findRoute(int id) const;
    void addRoute(std::unique_ptr<domain::Route> route);
    void removeRoute(int id);

    // Правку делает сам объект (edit), менеджер только пишет снимок «до» в журнал
    void recordEdit(int id, const std::string& beforeSnapshot);

    // ---------- Поиск и сортировка (алгоритмы кольца) ----------
    RouteView findRoutes(const RouteFilter& filter, SortMode sortMode) const;
    RouteView upcomingRoutes(const std::string& date, const std::string& time, std::size_t limit) const;
    // Цена участка, если заданы обе станции, иначе цена всего рейса
    double priceFor(const domain::Route& route, const std::string& from, const std::string& to) const;

    // ---------- Билеты ----------
    // Возвращает списанную сумму; бросает исключение, если купить нельзя
    double buyTicket(domain::Client& client, int routeId, const std::string& from, const std::string& to,
                     int count);

    // ---------- Отмена ----------
    bool undoLast();
    ActionLog& getJournal() noexcept { return journal; }

    // ---------- Только чтение для вывода ----------
    const domain::PersonRing& getPeople() const noexcept { return people; }
    const domain::RouteRing& getRoutes() const noexcept { return routes; }

private:
    storage::ScheduleStorage storage;
    domain::PersonRing people;
    domain::RouteRing routes;
    ActionLog journal{10};
};

// Текст объекта в формате файлов данных (снимок для журнала)
template <typename T>
std::string snapshotOf(const T& item);

} // namespace app

#include <sstream>

namespace app {

template <typename T>
std::string snapshotOf(const T& item) {
    std::ostringstream out;
    item.writeText(out);
    out << '\n';
    return out.str();
}

} // namespace app
