// src/core/exceptions/Exceptions.cpp
#include "core/exceptions/Exceptions.hpp"

namespace core {

AppException::AppException(const std::string& message, ErrorCode code, const std::string& context)
    : std::runtime_error(message), code(code), context(context) {}

ErrorCode AppException::getCode() const noexcept { return code; }
int AppException::getNumericCode() const noexcept { return static_cast<int>(code); }
ErrorCategory AppException::getCategory() const noexcept { return categoryOf(code); }
const std::string& AppException::getContext() const noexcept { return context; }

ValidationException::ValidationException(const std::string& message, ErrorCode code, const std::string& context)
    : AppException(message, code, context) {}

FileException::FileException(const std::string& message, ErrorCode code, const std::string& context)
    : AppException(message, code, context) {}

StorageException::StorageException(const std::string& message, ErrorCode code, const std::string& context)
    : AppException(message, code, context) {}

std::ostream& operator<<(std::ostream& os, const AppException& ex) {
    os << '[' << ex.getNumericCode() << "] " << ex.what();
    if (!ex.getContext().empty()) os << " (" << ex.getContext() << ')';
    return os;
}

} // namespace core
