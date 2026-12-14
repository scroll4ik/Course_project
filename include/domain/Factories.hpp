// include/domain/Factories.hpp
#pragma once

#include <memory>

#include "domain/routes/Route.hpp"
#include "domain/stations/Station.hpp"
#include "domain/users/Person.hpp"

namespace domain {

// Пустой объект нужного типа по тегу из файла или журнала
std::unique_ptr<Station> makeStation(int tag);
std::unique_ptr<Route> makeRoute(int tag);
std::unique_ptr<Person> makePerson(int tag);

} // namespace domain
