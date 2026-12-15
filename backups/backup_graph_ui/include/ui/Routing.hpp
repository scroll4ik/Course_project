// include/ui/Routing.hpp
#pragma once

#include <cstddef>

#include "app/Data.hpp"
#include "core/containers/Graph.hpp"
#include "core/containers/GraphAlgorithms.hpp"

namespace ui {

using RouteGraph = containers::Graph<domain::Station*, domain::Route*>;
using RoutePath = containers::PathResult<domain::Route*>;

enum class SearchMode { Cheapest = 1, FewestSegments = 2 };

// Единственное место, где считается цена участка для билета
inline double segmentPrice(const domain::Route& r, std::size_t from, std::size_t to) {
    return r.priceBetween(from, to);
}

RouteGraph buildGraph(const app::Data& d);
RoutePath findPath(const RouteGraph& g, SearchMode mode, int from, int to);
double printPath(const RoutePath& path);  // возвращает цену одного билета по всему пути
bool askStationPair(const app::Data& d, const domain::Station*& from, const domain::Station*& to);

void graphMenu(const app::Data& d);

} // namespace ui
