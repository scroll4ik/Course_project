// include/domain/routes/ComfortClass.hpp
#pragma once

#include <string>

namespace domain {

enum class ComfortClass { Placart = 1, Coupe = 2, Lux = 3 };

std::string comfortClassToString(ComfortClass comfortClass);
ComfortClass comfortClassFromInt(int value);

} // namespace domain
