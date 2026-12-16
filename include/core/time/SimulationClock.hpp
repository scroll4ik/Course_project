// include/core/time/SimulationClock.hpp
#pragma once

#include <ctime>
#include <string>

namespace core::time {

// Момент времени хранится как std::time_t, а std::tm нужен только для разбора, вывода и шагов по календарю.
// Перевод идёт через std::mktime/std::localtime, то есть зависит от часового пояса компьютера:
// одна и та же строка «ГГГГ-ММ-ДД ЧЧ:ММ» означает местное время.

// «ГГГГ-ММ-ДД» и «ЧЧ:ММ» -> момент; бросает ValidationException, если дата или время неверны
std::time_t parseDateTime(const std::string& date, const std::string& time);
std::string formatDate(std::time_t moment);   // ГГГГ-ММ-ДД
std::string formatTime(std::time_t moment);   // ЧЧ:ММ
// Шаг по календарю: минуты и дни через поля std::tm, нормализует mktime (23:50 + 15 мин -> 00:05)
std::time_t addCalendar(std::time_t moment, int minutes, int days);

// Модельные часы программы: идут только по командам пользователя
class SimulationClock {
public:
    SimulationClock();  // старт от текущего времени компьютера (минуты без секунд)

    std::time_t now() const noexcept { return current; }
    void set(std::time_t moment) noexcept { current = moment; }
    void advance(int minutes, int days) { current = addCalendar(current, minutes, days); }
    std::string toString() const { return formatDate(current) + ' ' + formatTime(current); }

private:
    std::time_t current;
};

} // namespace core::time
