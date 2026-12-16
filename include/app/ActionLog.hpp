// include/app/ActionLog.hpp
#pragma once

#include <algorithm>
#include <cstddef>
#include <ctime>
#include <string>
#include <utility>
#include <variant>

#include "core/containers/CircularList.hpp"
#include "core/exceptions/Exceptions.hpp"

namespace app {

enum class Operation { Add = 1, Remove = 2, Edit = 3 };

// Изменение расписания: что сделали с рейсом и каким он был до действия
struct RouteRecord {
    Operation operation;
    int id;
    int tag;               // вид рейса для фабрики
    std::string snapshot;  // текст рейса до действия (удаление и изменение)
};

// Покупка: отмена убирает билет, возвращает уплаченную сумму и места
struct BuyTicketRecord {
    int clientId;
    int routeId;
    int ticketId;
};

// Перевод модельных часов: отмена возвращает прежнее время (видимость, но не деньги)
struct AdvanceTimeRecord {
    std::time_t previous;
};

using LogRecord = std::variant<RouteRecord, BuyTicketRecord, AdvanceTimeRecord>;

// Журнал действий на кольце ограниченного размера, общий для всех видов записей.
// Новейшая запись всегда под курсором, самая старая - следующая за ней.
class ActionLog {
public:
    explicit ActionLog(std::size_t limit = 10) : maxRecords(std::max<std::size_t>(limit, 1)) {}

    bool empty() const noexcept { return records.empty(); }
    std::size_t size() const noexcept { return records.size(); }
    std::size_t capacity() const noexcept { return maxRecords; }
    void clear() noexcept { records.clear(); }

    void push(LogRecord record) {
        if (records.size() >= maxRecords) {  // вытесняем самую старую запись
            records.rotateNext();
            records.removeCurrent();
            if (!records.empty()) records.rotatePrev();
        }
        records.insert(std::move(record));
    }

    // Последняя запись без удаления: её убирают только после успешного отката
    const LogRecord& peek() const {
        if (records.empty()) {
            throw core::StorageException("Нет действий для отмены",
                                         core::ErrorCode::ContainerEmpty, "ActionLog::peek");
        }
        return records.peek();
    }

    void pop() {
        if (records.empty()) return;
        records.removeCurrent();
        if (!records.empty()) records.rotatePrev();
    }

    // Обход от самой старой записи к новейшей: от курсора идут новейшая, затем самая старая и далее
    template <typename Fn>
    void forEach(Fn fn) const {
        auto it = records.cbegin();
        if (it == records.cend()) return;
        const LogRecord& newest = *it;
        for (++it; it != records.cend(); ++it) fn(*it);
        fn(newest);
    }

private:
    core::CircularList<LogRecord> records;
    std::size_t maxRecords;
};

} // namespace app
