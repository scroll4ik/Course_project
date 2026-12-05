#include "core/exceptions/AppException.hpp"

#include <ostream>

namespace core {

AppException::AppException(const std::string& message,
                           ErrorCode code,
                           const std::string& context)
    : std::runtime_error(message), code(code), context(context) {}

ErrorCode AppException::getCode() const noexcept {
    return code;
}

int AppException::getNumericCode() const noexcept {
    return static_cast<int>(code);
}

const std::string& AppException::getContext() const noexcept {
    return context;
}

const char* AppException::getCategory() const noexcept {
    return "Системная ошибка";
}

std::string AppException::formatMessage() const {
    std::string result = "[" + std::string(getCategory()) + " #" + std::to_string(getNumericCode());
    if (!context.empty()) {
        result += " | " + context;
    }
    result += "] ";
    result += what();
    return result;
}

std::ostream& operator<<(std::ostream& os, const AppException& ex) {
    os << ex.formatMessage();
    return os;
}

} // namespace core