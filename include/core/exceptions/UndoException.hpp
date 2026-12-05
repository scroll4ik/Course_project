#pragma once

#include "core/exceptions/AppException.hpp"

namespace core {

class UndoException : public AppException {
public:
    explicit UndoException(const std::string& message,
                           ErrorCode code = ErrorCode::UndoError,
                           const std::string& commandName = "")
        : AppException(message, code, commandName) {}

    const char* getCategory() const noexcept override {
        return "Ошибка отмены (Undo)";
    }
};

} // namespace core