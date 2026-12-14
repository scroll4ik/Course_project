#pragma once

#include <string>

namespace domain {

enum class ComfortClass { Placart = 1, Coupe = 2, Lux = 3 };

enum class TrainKind {
    Base = 0,
    Passenger,
    Freight,
    Commuter,
    LongDistance,
    HeavyCargo,
    Postal,
    HighSpeed,
    ExpressMail
};

std::string comfortClassToString(ComfortClass comfortClass);
ComfortClass comfortClassFromInt(int value);

} // namespace domain