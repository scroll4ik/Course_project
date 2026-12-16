// include/domain/Collections.hpp
#pragma once

#include <array>
#include <memory>

#include "core/containers/CircularList.hpp"
#include "domain/routes/Route.hpp"
#include "domain/users/Person.hpp"

namespace domain {

// Все данные программы лежат в собственных кольцевых списках
using PersonRing = core::CircularList<std::unique_ptr<Person>>;
using RouteRing = core::CircularList<std::unique_ptr<Route>>;
// По кольцу на каждый вид рейса; индекс - RouteKind минус 1
using RouteRings = std::array<RouteRing, kRouteKindCount>;

std::size_t ringIndex(RouteKind kind) noexcept;

} // namespace domain
