#pragma once

#include <iosfwd>
#include <stdexcept>
#include <string>

#include "core/exceptions/ErrorCode.hpp"

namespace core {

/**
 * @brief Базовый класс всех исключений приложения.
 * Наследуется от std::runtime_error, хранит код из ErrorCode и контекст.
 */
class AppException : public std::runtime_error {
public:
    explicit AppException(const std::string& message,
                          ErrorCode code = ErrorCode::UnknownError,
                          const std::string& context = "");

    ~AppException() noexcept override = default;

    ErrorCode getCode() const noexcept;
    int getNumericCode() const noexcept;
    const std::string& getContext() const noexcept;

    virtual const char* getCategory() const noexcept;
    std::string formatMessage() const;

private:
    ErrorCode code;
    std::string context;
};

std::ostream& operator<<(std::ostream& os, const AppException& ex);

} // namespace core