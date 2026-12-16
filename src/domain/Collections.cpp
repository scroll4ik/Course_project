// src/domain/Collections.cpp
#include "domain/Collections.hpp"

namespace domain {

std::size_t ringIndex(RouteKind kind) noexcept { return static_cast<std::size_t>(kind) - 1; }

} // namespace domain
