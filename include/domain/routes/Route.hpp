// include/domain/routes/Route.hpp
#pragma once

#include <ctime>
#include <iostream>
#include <string>
#include <vector>

#include "core/io/Format.hpp"
#include "core/io/Table.hpp"

namespace domain {

using core::io::Money;

enum class RouteKind {
    Commuter = 1,
    LongDistance = 2,
    ExpressCommuter = 3,
    ZoneCommuter = 4,
    HighSpeed = 5,
    Night = 6
};

// Все виды рейсов: у каждого вида своё кольцо в менеджере и свой файл
inline constexpr RouteKind kAllRouteKinds[] = {
    RouteKind::Commuter, RouteKind::LongDistance, RouteKind::ExpressCommuter,
    RouteKind::ZoneCommuter, RouteKind::HighSpeed, RouteKind::Night};
inline constexpr std::size_t kRouteKindCount = 6;

// Единая таблица тарифов (числа учебные): ставка за перегон и базовый сбор, в копейках
struct TariffRate {
    Money perHop;
    Money baseFee;
};
TariffRate tariffFor(RouteKind kind) noexcept;

// Рейс: поезд проходит упорядоченную цепочку станций - по строке-названию на станцию.
// Первая станция - отправление, последняя - прибытие. Цену задаёт не администратор, а тариф.
class Route {
public:
    Route();
    virtual ~Route() noexcept = default;

    int getId() const noexcept;
    const std::string& getTrainName() const noexcept;
    const std::vector<std::string>& getStationNames() const noexcept;
    // Пустой объект из фабрики ещё не имеет станций - тогда бросают исключение
    const std::string& getOrigin() const;
    const std::string& getDestination() const;
    std::time_t getDeparture() const noexcept;
    bool isSeatAccounting() const noexcept;
    int getTotalSeats() const noexcept;
    int getFreeSeats() const noexcept;
    double getSpeed() const noexcept;

    // Каждый сеттер проверяет своё значение; места задаются вместе, так как зависят друг от друга
    void setId(int value);
    void setTrainName(const std::string& value);
    void setSpeed(double value);
    void setStationNames(const std::vector<std::string>& value);
    void setDeparture(std::time_t value) noexcept;
    void setSeats(bool accounting, int total, int free);

    // Есть ли в цепочке обе станции и идёт ли рейс от первой ко второй
    bool connects(const std::string& from, const std::string& to) const noexcept;
    // Цена одного места на участке, копейки:
    // round((перегоны × ставка + сбор) × комфорт × вид) + фиксированная доплата
    Money priceBetween(const std::string& from, const std::string& to) const;
    Money fullPrice() const;  // тот же расчёт для всего маршрута

    bool hasFreeSeats(int count = 1) const noexcept;
    void bookSeats(int count);
    void releaseSeats(int count) noexcept;  // откат покупки

    virtual RouteKind kind() const noexcept = 0;
    virtual void printTableHeader(std::ostream& os) const;
    virtual void printTableRow(std::ostream& os) const;
    virtual void writeText(std::ostream& os) const;
    virtual void readText(std::istream& is);
    virtual void edit();

    // Вывод через базовый тип: делегирует виртуальному printTableRow
    friend std::ostream& operator<<(std::ostream& os, const Route& r);
    friend std::istream& operator>>(std::istream& is, Route& r);

protected:
    // Дополнительные столбцы строки рейса (по одному набору на уровень наследования)
    virtual void writeExtra(std::ostream& os) const;
    virtual void readExtra(core::io::RowReader& row);

    // Части тарифа, которые меняют подклассы; неприменимое значение - 1 или 0
    virtual double kindFactor() const noexcept;
    virtual double comfortFactor() const noexcept;
    virtual Money fixedSurcharge() const noexcept;

private:
    static std::vector<std::string> readStationNames(std::istream& is, const char* countPrompt, bool interactive);
    std::size_t indexOf(const std::string& name) const noexcept;

    int id = 0;
    std::string trainName = "Поезд";
    double speed = 1.0;
    std::vector<std::string> stationNames;
    std::time_t departure = 0;
    bool seatAccounting = true;
    int totalSeats = 0;
    int freeSeats = 0;
};

} // namespace domain
