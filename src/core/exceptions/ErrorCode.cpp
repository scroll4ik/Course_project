// src/core/exceptions/ErrorCode.cpp
#include "core/exceptions/ErrorCode.hpp"

namespace core {

ErrorCategory categoryOf(ErrorCode code) noexcept {
    const int value = static_cast<int>(code);
    if (value >= 400) return ErrorCategory::Logic;
    if (value >= 300) return ErrorCategory::Storage;
    if (value >= 200) return ErrorCategory::File;
    if (value >= 100) return ErrorCategory::Validation;
    return ErrorCategory::Unknown;
}

} // namespace core
