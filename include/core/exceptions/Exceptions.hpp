// include/core/exceptions/Exceptions.hpp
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
                          const std::string& context = "");

    ErrorCode getCode() const noexcept;
    int getNumericCode() const noexcept;
    ErrorCategory getCategory() const noexcept;
    const std::string& getContext() const noexcept;

private:
    ErrorCode code;
    std::string context;
};

// Некорректные данные: ввод, сеттеры, конструкторы
class ValidationException : public AppException {
public:
    explicit ValidationException(const std::string& message,
                                 ErrorCode code = ErrorCode::ValidationError,
                                 const std::string& context = "");
};

// Ошибки файлов: открытие, чтение, запись, повреждённый формат
class FileException : public AppException {
public:
    explicit FileException(const std::string& message,
                           ErrorCode code = ErrorCode::FileError,
                           const std::string& context = "");
};

// Ошибки хранилища: пустой контейнер, сущность не найдена, дубликат
class StorageException : public AppException {
public:
    explicit StorageException(const std::string& message,
                              ErrorCode code = ErrorCode::StorageError,
                              const std::string& context = "");
};

std::ostream& operator<<(std::ostream& os, const AppException& ex);

} // namespace core
