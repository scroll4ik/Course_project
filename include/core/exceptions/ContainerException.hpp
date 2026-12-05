#pragma once

#include "core/exceptions/AppException.hpp"

namespace core {

class ContainerException : public AppException {
public:
    explicit ContainerException(const std::string& message,
                                ErrorCode code = ErrorCode::ContainerError,
                                const std::string& containerName = "")
        : AppException(message, code, containerName) {}

    const char* getCategory() const noexcept override {
        return "Ошибка контейнера";
    }
};

} // namespace core