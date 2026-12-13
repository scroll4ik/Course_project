#pragma once

namespace core {

enum class ErrorCode {
    UnknownError = 0,

    // Валидация данных: 1xx
    ValidationError = 100,
    EmptyValue,
    NonPositiveValue,
    ValueOutOfRange,

    // Файлы: 2xx
    FileError = 200,
    FileNotOpen,
    FileCorrupted,
    FileOpenFailed,

    // Хранилище в памяти: 3xx
    StorageError = 300,
    ContainerEmpty,
    EntityNotFound,
    DuplicateEntity,
    NotFound,
    VertexNotFound,
    DuplicateVertex,

    // Бизнес-логика: 4xx
    AuthFailed = 400,
    BookingFailed,
    NoFreeSeats
};

enum class ErrorCategory { Unknown, Validation, File, Storage, Logic };

constexpr ErrorCategory categoryOf(ErrorCode code) noexcept {
    const int value = static_cast<int>(code);
    if (value >= 400) return ErrorCategory::Logic;
    if (value >= 300) return ErrorCategory::Storage;
    if (value >= 200) return ErrorCategory::File;
    if (value >= 100) return ErrorCategory::Validation;
    return ErrorCategory::Unknown;
}

} // namespace core