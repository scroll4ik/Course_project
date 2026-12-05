#pragma once

#include "core/exceptions/AppException.hpp"

namespace core {

class AuthException : public AppException {
public:
    explicit AuthException(const std::string& message,
                           ErrorCode code = ErrorCode::AuthError,
                           const std::string& login = "")
        : AppException(message, code, login) {}

    const char* getCategory() const noexcept override {
        return "Ошибка доступа";
    }
};

} // namespace core