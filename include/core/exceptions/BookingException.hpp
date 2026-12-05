#pragma once

#include "core/exceptions/AppException.hpp"

namespace core {

class BookingException : public AppException {
public:
    explicit BookingException(const std::string& message,
                              ErrorCode code = ErrorCode::BookingError,
                              const std::string& details = "")
        : AppException(message, code, details) {}

    const char* getCategory() const noexcept override {
        return "Ошибка бронирования";
    }
};

} // namespace core