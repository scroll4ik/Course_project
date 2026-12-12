#pragma once

#include <ostream>
#include <stdexcept>
#include <string>

#include "core/exceptions/ErrorCode.hpp"

namespace core {

class AppException : public std::runtime_error {
public:
    explicit AppException(const std::string& message,
                          ErrorCode code = ErrorCode::UnknownError,
                          const std::string& context = "")
        : std::runtime_error(message), code(code), context(context) {}

    ErrorCode getCode() const noexcept { return code; }
    int getNumericCode() const noexcept { return static_cast<int>(code); }
    ErrorCategory getCategory() const noexcept { return categoryOf(code); }
    const std::string& getContext() const noexcept { return context; }

private:
    ErrorCode code;
    std::string context;
};

// Некорректные данные: ввод, сеттеры, конструкторы
class ValidationException : public AppException {
public:
    explicit ValidationException(const std::string& message,
                                 ErrorCode code = ErrorCode::ValidationError,
                                 const std::string& context = "")
        : AppException(message, code, context) {}
};

// Ошибки файлов: открытие, чтение, запись, повреждённый формат
class FileException : public AppException {
public:
    explicit FileException(const std::string& message,
                           ErrorCode code = ErrorCode::FileError,
                           const std::string& context = "")
        : AppException(message, code, context) {}
};

// Ошибки хранилища: пустой контейнер, сущность не найдена, дубликат
class StorageException : public AppException {
public:
    explicit StorageException(const std::string& message,
                              ErrorCode code = ErrorCode::StorageError,
                              const std::string& context = "")
        : AppException(message, code, context) {}
};

inline std::ostream& operator<<(std::ostream& os, const AppException& ex) {
    os << '[' << ex.getNumericCode() << "] " << ex.what();
    if (!ex.getContext().empty()) os << " (" << ex.getContext() << ')';
    return os;
}

} // namespace core