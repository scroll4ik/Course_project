// src/domain/Factories.cpp
#include "domain/Factories.hpp"

#include "domain/routes/CommuterRoute.hpp"
#include "domain/routes/ExpressCommuterRoute.hpp"
#include "domain/routes/HighSpeedRoute.hpp"
#include "domain/routes/LongDistanceRoute.hpp"
#include "domain/routes/NightRoute.hpp"
#include "domain/routes/ZoneCommuterRoute.hpp"
#include "domain/stations/HaltStation.hpp"
#include "domain/stations/TerminalStation.hpp"
#include "domain/users/Admin.hpp"
#include "domain/users/Client.hpp"

namespace domain {

std::unique_ptr<Station> makeStation(int tag) {
    switch (static_cast<StationKind>(tag)) {
        case StationKind::Terminal: return std::make_unique<TerminalStation>();
        case StationKind::Halt:     return std::make_unique<HaltStation>();
    }
    return nullptr;
}

std::unique_ptr<Route> makeRoute(int tag) {
    switch (static_cast<RouteKind>(tag)) {
        case RouteKind::Commuter:        return std::make_unique<CommuterRoute>();
        case RouteKind::LongDistance:    return std::make_unique<LongDistanceRoute>();
        case RouteKind::ExpressCommuter: return std::make_unique<ExpressCommuterRoute>();
        case RouteKind::ZoneCommuter:    return std::make_unique<ZoneCommuterRoute>();
        case RouteKind::HighSpeed:       return std::make_unique<HighSpeedRoute>();
        case RouteKind::Night:           return std::make_unique<NightRoute>();
    }
    return nullptr;
}

std::unique_ptr<Person> makePerson(int tag) {
    switch (static_cast<PersonRole>(tag)) {
        case PersonRole::Admin:  return std::make_unique<Admin>();
        case PersonRole::Client: return std::make_unique<Client>();
    }
    return nullptr;
}

} // namespace domain
