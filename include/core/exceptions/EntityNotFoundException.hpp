#pragma once

#include "core/exceptions/AppException.hpp"

namespace core {

class EntityNotFoundException : public AppException {
public:
    explicit EntityNotFoundException(const std::string& message,
                                     ErrorCode code = ErrorCode::EntityNotFound,
                                     const std::string& entityInfo = "")
        : AppException(message, code, entityInfo) {}

    const char* getCategory() const noexcept override {
        return "Объект не найден";
    }
};

} // namespace core