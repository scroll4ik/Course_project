// include/domain/users/Ticket.hpp
#pragma once

#include <ctime>
#include <iostream>
#include <string>

#include "core/io/Format.hpp"
#include "core/io/Table.hpp"

namespace domain {

// Одна покупка: несколько мест на участке рейса. Рейс хранится по ID, а не указателем.
// Уплаченная сумма фиксируется при покупке и не пересчитывается.
class Ticket {
public:
    int id = 0;
    int routeId = 0;
    std::time_t purchasedAt = 0;
    std::time_t validUntil = 0;  // время отправления рейса
    std::string from;
    std::string to;
    int seats = 0;
    core::io::Money paid = 0;  // копейки

    // То же правило, что у рейса: билет активен, пока now <= отправления
    bool isActive(std::time_t now) const noexcept;

    // Столбцы строки таблицы (без перевода строки)
    void writeText(std::ostream& os) const;
    void readRow(core::io::RowReader& row);
};

} // namespace domain
