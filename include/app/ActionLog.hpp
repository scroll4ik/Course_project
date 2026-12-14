// include/app/ActionLog.hpp
#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>

#include "core/containers/CircularList.hpp"
#include "core/exceptions/Exceptions.hpp"

namespace app {

enum class Operation { Add = 1, Remove = 2, Edit = 3 };
enum class Entity { Station = 1, Route = 2 };

// Одна запись журнала: что сделали, с каким объектом и каким он был до действия
struct LogRecord {
    Operation operation;
    Entity entity;
    int id;
    int tag;               // тип объекта для фабрики (нужен при откате удаления)
    std::string snapshot;  // текст объекта до действия (удаление и изменение)
};

// Журнал действий на кольце ограниченного размера.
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

    LogRecord pop() {
        if (records.empty()) {
            throw core::StorageException("Нет действий для отмены",
                                         core::ErrorCode::ContainerEmpty, "ActionLog::pop");
        }
        LogRecord record = records.removeCurrent();
        if (!records.empty()) records.rotatePrev();
        return record;
    }

    // Обход от самой старой записи к новейшей
    template <typename Fn>
    void forEach(Fn fn) {
        if (records.empty()) return;
        records.rotateNext();
        for (const auto& record : records) fn(record);
        records.rotatePrev();
    }

private:
    core::CircularList<LogRecord> records;
    std::size_t maxRecords;
};

} // namespace app
