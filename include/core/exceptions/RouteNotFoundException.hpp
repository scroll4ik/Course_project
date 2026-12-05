#pragma once

#include "core/exceptions/AppException.hpp"

namespace core {

class RouteNotFoundException : public AppException {
public:
    explicit RouteNotFoundException(const std::string& message,
                                    ErrorCode code = ErrorCode::RouteNotFound,
                                    const std::string& routeInfo = "")
        : AppException(message, code, routeInfo) {}

    const char* getCategory() const noexcept override {
        return "Маршрут не найден";
    }
};

} // namespace core