// src/core/time/SimulationClock.cpp
#include "core/time/SimulationClock.hpp"

#include <cctype>

#include "core/exceptions/Exceptions.hpp"

namespace core::time {

namespace {

// Строка из цифр и разделителей по шаблону, например "dddd-dd-dd"
bool matches(const std::string& text, const char* pattern) {
    std::size_t i = 0;
    for (; pattern[i] != '\0'; ++i) {
        if (i >= text.size()) return false;
        const bool digit = std::isdigit(static_cast<unsigned char>(text[i])) != 0;
        if (pattern[i] == 'd' ? !digit : text[i] != pattern[i]) return false;
    }
    return i == text.size();
}

[[noreturn]] void invalid(const char* message) {
    throw ValidationException(message, ErrorCode::ValueOutOfRange, "core::time::parseDateTime");
}

std::tm toTm(std::time_t moment) {
    std::tm result{};
    const std::tm* local = std::localtime(&moment);
    if (local) result = *local;
    return result;
}

} // namespace

std::time_t parseDateTime(const std::string& date, const std::string& time) {
    if (!matches(date, "dddd-dd-dd")) invalid("Дата должна быть в формате ГГГГ-ММ-ДД");
    if (!matches(time, "dd:dd")) invalid("Время должно быть в формате ЧЧ:ММ");

    const int year = std::stoi(date.substr(0, 4));
    const int month = std::stoi(date.substr(5, 2));
    const int day = std::stoi(date.substr(8, 2));
    const int hour = std::stoi(time.substr(0, 2));
    const int minute = std::stoi(time.substr(3, 2));
    if (year < 1970 || month < 1 || month > 12 || day < 1 || day > 31) invalid("Такой даты нет");
    if (hour > 23 || minute > 59) invalid("Время должно быть от 00:00 до 23:59");

    std::tm tm{};
    tm.tm_year = year - 1900;
    tm.tm_mon = month - 1;
    tm.tm_mday = day;
    tm.tm_hour = hour;
    tm.tm_min = minute;
    tm.tm_isdst = -1;  // летнее время определяет сама библиотека
    const std::time_t result = std::mktime(&tm);
    if (result == static_cast<std::time_t>(-1)) invalid("Дату нельзя перевести во время");
    // mktime нормализует поля: 31 апреля станет 1 мая - такую дату считаем ошибкой
    if (tm.tm_year != year - 1900 || tm.tm_mon != month - 1 || tm.tm_mday != day) invalid("Такой даты нет");
    if (tm.tm_hour != hour || tm.tm_min != minute) invalid("Такого времени нет в этот день (переход часов)");
    return result;
}

std::string formatDate(std::time_t moment) {
    const std::tm tm = toTm(moment);
    char buffer[16];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &tm);
    return buffer;
}

std::string formatTime(std::time_t moment) {
    const std::tm tm = toTm(moment);
    char buffer[8];
    std::strftime(buffer, sizeof(buffer), "%H:%M", &tm);
    return buffer;
}

std::time_t addCalendar(std::time_t moment, int minutes, int days) {
    std::tm tm = toTm(moment);
    tm.tm_min += minutes;
    tm.tm_mday += days;
    tm.tm_isdst = -1;
    const std::time_t result = std::mktime(&tm);
    if (result == static_cast<std::time_t>(-1)) invalid("Время вне допустимого диапазона");
    return result;
}

SimulationClock::SimulationClock() {
    const std::time_t real = std::time(nullptr);
    current = parseDateTime(formatDate(real), formatTime(real));
}

std::time_t SimulationClock::now() const noexcept { return current; }
void SimulationClock::set(std::time_t moment) noexcept { current = moment; }
void SimulationClock::advance(int minutes, int days) { current = addCalendar(current, minutes, days); }
std::string SimulationClock::toString() const { return formatDate(current) + ' ' + formatTime(current); }

} // namespace core::time
