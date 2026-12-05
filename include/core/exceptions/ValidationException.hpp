#pragma once

#include "core/exceptions/AppException.hpp"

namespace core {

class ValidationException : public AppException {
public:
    explicit ValidationException(const std::string& message,
                                 ErrorCode code = ErrorCode::ValidationError,
                                 const std::string& field = "")
        : AppException(message, code, field) {}

    const char* getCategory() const noexcept override {
        return "Ошибка валидации";
    }
};

} // namespace core