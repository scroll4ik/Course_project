#pragma once

#include "core/exceptions/AppException.hpp"

namespace core {

class FileIOException : public AppException {
public:
    explicit FileIOException(const std::string& message,
                             ErrorCode code = ErrorCode::FileError,
                             const std::string& filePath = "")
        : AppException(message, code, filePath) {}

    const char* getCategory() const noexcept override {
        return "Ошибка файла";
    }
};

} // namespace core