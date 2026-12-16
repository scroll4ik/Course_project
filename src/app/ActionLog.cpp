// src/app/ActionLog.cpp
#include "app/ActionLog.hpp"

namespace app {

ActionLog::ActionLog(std::size_t limit) : maxRecords(std::max<std::size_t>(limit, 1)) {}

bool ActionLog::empty() const noexcept { return records.empty(); }
std::size_t ActionLog::size() const noexcept { return records.size(); }
std::size_t ActionLog::capacity() const noexcept { return maxRecords; }
void ActionLog::clear() noexcept { records.clear(); }

void ActionLog::push(LogRecord record) {
    if (records.size() >= maxRecords) {  // вытесняем самую старую запись
        records.rotateNext();
        records.removeCurrent();
        if (!records.empty()) records.rotatePrev();
    }
    records.insert(std::move(record));
}

const LogRecord& ActionLog::peek() const {
    if (records.empty()) {
        throw core::StorageException("Нет действий для отмены",
                                     core::ErrorCode::ContainerEmpty, "ActionLog::peek");
    }
    return records.peek();
}

void ActionLog::pop() {
    if (records.empty()) return;
    records.removeCurrent();
    if (!records.empty()) records.rotatePrev();
}

} // namespace app
