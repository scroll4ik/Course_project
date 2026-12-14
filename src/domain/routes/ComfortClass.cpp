// src/domain/routes/ComfortClass.cpp
#include "domain/routes/ComfortClass.hpp"

#include "core/exceptions/Exceptions.hpp"

namespace domain {

std::string comfortClassToString(ComfortClass comfortClass) {
    switch (comfortClass) {
        case ComfortClass::Placart: return "Плацкарт";
        case ComfortClass::Coupe:   return "Купе";
        case ComfortClass::Lux:     return "Люкс";
    }
    return "Неизвестно";
}

ComfortClass comfortClassFromInt(int value) {
    if (value < 1 || value > 3) {
        throw core::ValidationException("Класс комфорта должен быть от 1 до 3",
                                        core::ErrorCode::ValueOutOfRange, "ComfortClass");
    }
    return static_cast<ComfortClass>(value);
}

} // namespace domain
