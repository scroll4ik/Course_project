// src/domain/routes/Route.cpp
#include "domain/routes/Route.hpp"

#include <algorithm>
#include <cmath>

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"
#include "core/time/SimulationClock.hpp"

namespace domain {

using core::io::Align;

TariffRate tariffFor(RouteKind kind) noexcept {
    switch (kind) {
        case RouteKind::Commuter:        return {50, 30};
        case RouteKind::ZoneCommuter:    return {40, 30};
        case RouteKind::ExpressCommuter: return {60, 30};
        case RouteKind::LongDistance:    return {150, 50};
        case RouteKind::HighSpeed:       return {200, 50};
        case RouteKind::Night:           return {150, 50};
    }
    return {0, 0};
}

namespace {

core::ValidationException invalid(const std::string& message, core::ErrorCode code, const char* field) {
    return core::ValidationException(message, code, field);
}

std::time_t readDeparture(std::istream& is, const char* datePrompt, const char* timePrompt) {
    const std::string date = core::io::inputLine(is, datePrompt, "Route::departureDate");
    const std::string time = core::io::inputLine(is, timePrompt, "Route::departureTime");
    return core::time::parseDateTime(date, time);
}

} // namespace

Route::Route() = default;

int Route::getId() const noexcept { return id; }
const std::string& Route::getTrainName() const noexcept { return trainName; }
const std::vector<std::string>& Route::getStationNames() const noexcept { return stationNames; }

const std::string& Route::getOrigin() const {
    if (stationNames.empty()) {
        throw core::StorageException("У рейса ещё нет станций", core::ErrorCode::ContainerEmpty, "Route::getOrigin");
    }
    return stationNames.front();
}

const std::string& Route::getDestination() const {
    if (stationNames.empty()) {
        throw core::StorageException("У рейса ещё нет станций", core::ErrorCode::ContainerEmpty, "Route::getDestination");
    }
    return stationNames.back();
}

std::time_t Route::getDeparture() const noexcept { return departure; }
bool Route::isSeatAccounting() const noexcept { return seatAccounting; }
int Route::getTotalSeats() const noexcept { return totalSeats; }
int Route::getFreeSeats() const noexcept { return freeSeats; }

double Route::getSpeed() const noexcept { return speed; }

void Route::setId(int value) {
    if (value <= 0) throw invalid("ID маршрута должен быть положительным", core::ErrorCode::NonPositiveValue, "Route::id");
    id = value;
}

void Route::setTrainName(const std::string& value) {
    if (value.empty()) throw invalid("Название поезда не может быть пустым", core::ErrorCode::EmptyValue, "Route::trainName");
    trainName = value;
}

void Route::setSpeed(double value) {
    if (value <= 0.0) throw invalid("Скорость поезда должна быть больше нуля", core::ErrorCode::NonPositiveValue, "Route::speed");
    speed = value;
}

// Не меньше двух станций, названия непустые и не повторяются
void Route::setStationNames(const std::vector<std::string>& value) {
    using core::ErrorCode;
    if (value.size() < 2) {
        throw invalid("В маршруте должно быть не меньше двух станций", ErrorCode::ValueOutOfRange, "Route::stations");
    }
    for (auto it = value.begin(); it != value.end(); ++it) {
        if (it->empty()) throw invalid("Пустое название станции", ErrorCode::EmptyValue, "Route::stations");
        if (std::find(it + 1, value.end(), *it) != value.end()) {
            throw invalid("Станция «" + *it + "» повторяется в маршруте", ErrorCode::ValueOutOfRange, "Route::stations");
        }
    }
    stationNames = value;
}

void Route::setDeparture(std::time_t value) noexcept { departure = value; }

void Route::setSeats(bool accounting, int total, int free) {
    using core::ErrorCode;
    if (!accounting && (total != 0 || free != 0)) {
        throw invalid("Учёт мест отключён, а места заданы", ErrorCode::ValueOutOfRange, "Route::totalSeats");
    }
    if (accounting && total <= 0) {
        throw invalid("При включённом учёте мест их число должно быть больше нуля",
                      ErrorCode::NonPositiveValue, "Route::totalSeats");
    }
    if (free < 0 || free > total) {
        throw invalid("Свободных мест должно быть от 0 до общего числа мест", ErrorCode::ValueOutOfRange,
                      "Route::freeSeats");
    }
    seatAccounting = accounting;
    totalSeats = total;
    freeSeats = free;
}

// Число станций, затем по одному названию на строку; interactive - с подсказкой для каждой
std::vector<std::string> Route::readStationNames(std::istream& is, const char* countPrompt, bool interactive) {
    const int count = core::io::inputInt(is, countPrompt, "Route::stations", 2);
    std::vector<std::string> names;
    for (int i = 0; i < count; ++i) {
        const std::string prompt = interactive ? "Станция №" + std::to_string(i + 1) + ": " : "";
        names.push_back(core::io::inputLine(is, prompt.c_str(), "Route::stationName"));
    }
    return names;
}

std::size_t Route::indexOf(const std::string& name) const noexcept {
    for (std::size_t i = 0; i < stationNames.size(); ++i) {
        if (stationNames[i] == name) return i;
    }
    return stationNames.size();
}

// Обе станции есть в цепочке, и отправление стоит раньше прибытия
bool Route::connects(const std::string& from, const std::string& to) const noexcept {
    const std::size_t a = indexOf(from);
    const std::size_t b = indexOf(to);
    return a < b && b < stationNames.size();
}

// Число перегонов - разность индексов; километраж и скорость в тариф не входят.
// Округление до копейки одно, фиксированная доплата прибавляется после него
Money Route::priceBetween(const std::string& from, const std::string& to) const {
    if (!connects(from, to)) {
        throw core::ValidationException("Рейс не идёт от «" + from + "» до «" + to + "»",
                                        core::ErrorCode::ValueOutOfRange, "Route::priceBetween");
    }
    const auto hops = static_cast<Money>(indexOf(to) - indexOf(from));
    const TariffRate rate = tariffFor(kind());
    const double base = static_cast<double>(hops * rate.perHop + rate.baseFee);
    return std::llround(base * comfortFactor() * kindFactor()) + fixedSurcharge();
}

Money Route::fullPrice() const { return priceBetween(getOrigin(), getDestination()); }

bool Route::hasFreeSeats(int count) const noexcept {
    return !seatAccounting || freeSeats >= count;
}

void Route::writeExtra(std::ostream&) const {}
void Route::readExtra(core::io::RowReader&) {}
double Route::kindFactor() const noexcept { return 1.0; }
double Route::comfortFactor() const noexcept { return 1.0; }
Money Route::fixedSurcharge() const noexcept { return 0; }

void Route::bookSeats(int count) {
    if (count <= 0) {
        throw core::ValidationException("Число бронируемых мест должно быть больше нуля",
                                        core::ErrorCode::NonPositiveValue, "Route::bookSeats");
    }
    if (!seatAccounting) return;
    if (count > freeSeats) {
        throw core::AppException("Недостаточно свободных мест", core::ErrorCode::NoFreeSeats, "Route::bookSeats");
    }
    freeSeats -= count;
}

void Route::releaseSeats(int count) noexcept {
    if (seatAccounting) freeSeats = std::min(totalSeats, freeSeats + count);
}

void Route::printTableHeader(std::ostream& os) const {
    os << '|';
    core::io::printCell(os, "ID", 5, Align::Right);
    core::io::printCell(os, "Поезд", 18);
    core::io::printCell(os, "км/ч", 5, Align::Right);
    core::io::printCell(os, "Откуда", 16);
    core::io::printCell(os, "Куда", 16);
    core::io::printCell(os, "Станций", 7, Align::Right);
    core::io::printCell(os, "Дата", 10);
    core::io::printCell(os, "Время", 5);
    core::io::printCell(os, "Цена, BYN", 9, Align::Right);
    core::io::printCell(os, "Места", 9, Align::Right);
}

void Route::printTableRow(std::ostream& os) const {
    os << '|';
    core::io::printCell(os, std::to_string(id), 5, Align::Right);
    core::io::printCell(os, trainName, 18);
    core::io::printCell(os, core::io::formatDouble(speed, 0), 5, Align::Right);
    core::io::printCell(os, getOrigin(), 16);
    core::io::printCell(os, getDestination(), 16);
    core::io::printCell(os, std::to_string(stationNames.size()), 7, Align::Right);
    core::io::printCell(os, core::time::formatDate(departure), 10);
    core::io::printCell(os, core::time::formatTime(departure), 5);
    core::io::printCell(os, core::io::formatMoney(fullPrice()), 9, Align::Right);
    if (!seatAccounting) {
        core::io::printCell(os, "-", 9, Align::Right, core::io::Style::Muted);
    } else {
        core::io::printCell(os, std::to_string(freeSeats) + "/" + std::to_string(totalSeats), 9,
                            Align::Right, freeSeats == 0 ? core::io::Style::Warning : core::io::Style::Muted);
    }
}

std::ostream& operator<<(std::ostream& os, const Route& r) {
    r.printTableRow(os);
    return os;
}

std::istream& operator>>(std::istream& is, Route& r) {
    r.setId(core::io::inputInt(is, "Введите ID маршрута: ", "Route::id"));
    r.setTrainName(core::io::inputLine(is, "Название поезда: ", "Route::trainName"));
    r.setSpeed(core::io::inputDouble(is, "Скорость поезда (км/ч): ", "Route::speed", 1.0));
    r.setStationNames(Route::readStationNames(is, "Сколько станций в маршруте (минимум 2): ", true));
    r.setDeparture(readDeparture(is, "Дата отправления (ГГГГ-ММ-ДД): ", "Время отправления (ЧЧ:ММ): "));
    const bool accounting = core::io::inputBool(is, "Учитывать места (1 - да, 0 - нет): ", "Route::seatAccounting");
    const int total = accounting ? core::io::inputInt(is, "Количество мест: ", "Route::totalSeats", 1) : 0;
    r.setSeats(accounting, total, total);
    return is;
}

// Формат записи - строка таблицы и под ней цепочка станций:
// id | поезд | скорость | учёт мест | всего | свободно | дата | время | [столбцы вида рейса]
// станция 1 -> станция 2 -> ... -> станция n
void Route::writeText(std::ostream& os) const {
    using core::io::kColumnSep;
    os << id << kColumnSep << core::io::cleanCell(trainName) << kColumnSep << speed << kColumnSep
       << (seatAccounting ? 1 : 0) << kColumnSep << totalSeats << kColumnSep << freeSeats << kColumnSep
       << core::time::formatDate(departure) << kColumnSep << core::time::formatTime(departure);
    writeExtra(os);
    os << '\n';
    for (std::size_t i = 0; i < stationNames.size(); ++i) {
        os << (i ? " -> " : "") << core::io::cleanCell(stationNames[i]);
    }
}

void Route::readText(std::istream& is) {
    core::io::RowReader row(core::io::readRowLine(is, "Route::row"));
    setId(row.nextInt("Route::id"));
    setTrainName(row.next("Route::trainName"));
    setSpeed(row.nextDouble("Route::speed"));
    const bool accounting = row.nextInt("Route::seatAccounting", 0, 1) == 1;
    const int total = row.nextInt("Route::totalSeats", 0);
    const int free = row.nextInt("Route::freeSeats", 0);
    setSeats(accounting, total, free);
    const std::string date = row.next("Route::departureDate");
    setDeparture(core::time::parseDateTime(date, row.next("Route::departureTime")));
    readExtra(row);

    core::io::RowReader chain(core::io::readRowLine(is, "Route::stations"), "->");
    std::vector<std::string> names;
    do names.push_back(chain.next("Route::stationName"));
    while (chain.hasNext());
    setStationNames(names);
}

// ---------------------------------------------------------------- edit

void Route::edit() {
    std::cout << "Что изменить:\n1. Дату и время отправления\n2. Количество мест\n"
                 "3. Название поезда\n4. Скорость\n5. Цепочку станций\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "Route::edit", 0, 5)) {
        case 1:
            setDeparture(readDeparture(std::cin, "Новая дата (ГГГГ-ММ-ДД): ", "Новое время (ЧЧ:ММ): "));
            break;
        case 2: {
            if (!isSeatAccounting()) {
                std::cout << "На этом рейсе места не учитываются.\n";
                return;
            }
            const int booked = getTotalSeats() - getFreeSeats();
            const int total = core::io::inputInt(std::cin, "Новое количество мест: ", "Route::totalSeats", 1);
            if (total < booked) {
                throw invalid("Мест меньше, чем уже куплено", core::ErrorCode::ValueOutOfRange, "Route::totalSeats");
            }
            setSeats(true, total, total - booked);
            break;
        }
        case 3: setTrainName(core::io::inputLine(std::cin, "Новое название поезда: ", "Route::trainName")); break;
        case 4: setSpeed(core::io::inputDouble(std::cin, "Новая скорость (км/ч): ", "Route::speed", 1.0)); break;
        case 5: setStationNames(readStationNames(std::cin, "Сколько станций (минимум 2): ", true)); break;
        default: return;
    }
}

} // namespace domain
