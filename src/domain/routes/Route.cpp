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

int Route::getId() const noexcept { return data.id; }
const std::string& Route::getTrainName() const noexcept { return data.trainName; }
const std::vector<std::string>& Route::getStationNames() const noexcept { return data.stationNames; }

const std::string& Route::getOrigin() const {
    if (data.stationNames.empty()) {
        throw core::StorageException("У рейса ещё нет станций", core::ErrorCode::ContainerEmpty, "Route::getOrigin");
    }
    return data.stationNames.front();
}

const std::string& Route::getDestination() const {
    if (data.stationNames.empty()) {
        throw core::StorageException("У рейса ещё нет станций", core::ErrorCode::ContainerEmpty, "Route::getDestination");
    }
    return data.stationNames.back();
}

std::time_t Route::getDeparture() const noexcept { return data.departure; }
bool Route::isSeatAccounting() const noexcept { return data.seatAccounting; }
int Route::getTotalSeats() const noexcept { return data.totalSeats; }
int Route::getFreeSeats() const noexcept { return data.freeSeats; }

// Инвариант рейса целиком: ID, поезд, не меньше двух уникальных станций и согласованные места
void Route::validate(const Data& d) {
    using core::ErrorCode;
    if (d.id <= 0) throw invalid("ID маршрута должен быть положительным", ErrorCode::NonPositiveValue, "Route::id");
    if (d.trainName.empty()) throw invalid("Название поезда не может быть пустым", ErrorCode::EmptyValue, "Route::trainName");
    if (d.speed <= 0.0) throw invalid("Скорость поезда должна быть больше нуля", ErrorCode::NonPositiveValue, "Route::speed");
    if (d.stationNames.size() < 2) {
        throw invalid("В маршруте должно быть не меньше двух станций", ErrorCode::ValueOutOfRange, "Route::stations");
    }
    for (auto it = d.stationNames.begin(); it != d.stationNames.end(); ++it) {
        if (it->empty()) throw invalid("Пустое название станции", ErrorCode::EmptyValue, "Route::stations");
        if (std::find(it + 1, d.stationNames.end(), *it) != d.stationNames.end()) {
            throw invalid("Станция «" + *it + "» повторяется в маршруте", ErrorCode::ValueOutOfRange, "Route::stations");
        }
    }
    if (!d.seatAccounting && (d.totalSeats != 0 || d.freeSeats != 0)) {
        throw invalid("Учёт мест отключён, а места заданы", ErrorCode::ValueOutOfRange, "Route::totalSeats");
    }
    if (d.seatAccounting && d.totalSeats <= 0) {
        throw invalid("При включённом учёте мест их число должно быть больше нуля",
                      ErrorCode::NonPositiveValue, "Route::totalSeats");
    }
    if (d.freeSeats < 0 || d.freeSeats > d.totalSeats) {
        throw invalid("Свободных мест должно быть от 0 до общего числа мест", ErrorCode::ValueOutOfRange,
                      "Route::freeSeats");
    }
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
    for (std::size_t i = 0; i < data.stationNames.size(); ++i) {
        if (data.stationNames[i] == name) return i;
    }
    return data.stationNames.size();
}

// Обе станции есть в цепочке, и отправление стоит раньше прибытия
bool Route::connects(const std::string& from, const std::string& to) const noexcept {
    const std::size_t a = indexOf(from);
    const std::size_t b = indexOf(to);
    return a < b && b < data.stationNames.size();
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
    return !data.seatAccounting || data.freeSeats >= count;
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
    if (!data.seatAccounting) return;
    if (count > data.freeSeats) {
        throw core::AppException("Недостаточно свободных мест", core::ErrorCode::NoFreeSeats, "Route::bookSeats");
    }
    data.freeSeats -= count;
}

void Route::releaseSeats(int count) noexcept {
    if (data.seatAccounting) data.freeSeats = std::min(data.totalSeats, data.freeSeats + count);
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
    core::io::printCell(os, std::to_string(data.id), 5, Align::Right);
    core::io::printCell(os, data.trainName, 18);
    core::io::printCell(os, core::io::formatDouble(data.speed, 0), 5, Align::Right);
    core::io::printCell(os, getOrigin(), 16);
    core::io::printCell(os, getDestination(), 16);
    core::io::printCell(os, std::to_string(data.stationNames.size()), 7, Align::Right);
    core::io::printCell(os, core::time::formatDate(data.departure), 10);
    core::io::printCell(os, core::time::formatTime(data.departure), 5);
    core::io::printCell(os, core::io::formatMoney(fullPrice()), 9, Align::Right);
    if (!data.seatAccounting) {
        core::io::printCell(os, "-", 9, Align::Right, core::io::Style::Muted);
    } else {
        core::io::printCell(os, std::to_string(data.freeSeats) + "/" + std::to_string(data.totalSeats), 9,
                            Align::Right, data.freeSeats == 0 ? core::io::Style::Warning : core::io::Style::Muted);
    }
}

std::ostream& operator<<(std::ostream& os, const Route& r) {
    r.printTableRow(os);
    return os;
}

std::istream& operator>>(std::istream& is, Route& r) {
    Route::Data d;
    d.id = core::io::inputInt(is, "Введите ID маршрута: ", "Route::id");
    d.trainName = core::io::inputLine(is, "Название поезда: ", "Route::trainName");
    d.speed = core::io::inputDouble(is, "Скорость поезда (км/ч): ", "Route::speed", 1.0);
    d.stationNames = Route::readStationNames(is, "Сколько станций в маршруте (минимум 2): ", true);
    d.departure = readDeparture(is, "Дата отправления (ГГГГ-ММ-ДД): ", "Время отправления (ЧЧ:ММ): ");
    d.seatAccounting = core::io::inputBool(is, "Учитывать места (1 - да, 0 - нет): ", "Route::seatAccounting");
    if (d.seatAccounting) {
        d.totalSeats = core::io::inputInt(is, "Количество мест: ", "Route::totalSeats", 1);
        d.freeSeats = d.totalSeats;
    }
    Route::validate(d);
    r.data = d;
    return is;
}

// Формат записи - строка таблицы и под ней цепочка станций:
// id | поезд | скорость | учёт мест | всего | свободно | дата | время | [столбцы вида рейса]
// станция 1 -> станция 2 -> ... -> станция n
void Route::writeText(std::ostream& os) const {
    using core::io::kColumnSep;
    os << data.id << kColumnSep << core::io::cleanCell(data.trainName) << kColumnSep << data.speed << kColumnSep
       << (data.seatAccounting ? 1 : 0) << kColumnSep << data.totalSeats << kColumnSep << data.freeSeats << kColumnSep
       << core::time::formatDate(data.departure) << kColumnSep << core::time::formatTime(data.departure);
    writeExtra(os);
    os << '\n';
    for (std::size_t i = 0; i < data.stationNames.size(); ++i) {
        os << (i ? " -> " : "") << core::io::cleanCell(data.stationNames[i]);
    }
}

void Route::readText(std::istream& is) {
    core::io::RowReader row(core::io::readRowLine(is, "Route::row"));
    Data d;
    d.id = row.nextInt("Route::id");
    d.trainName = row.next("Route::trainName");
    d.speed = row.nextDouble("Route::speed");
    d.seatAccounting = row.nextInt("Route::seatAccounting", 0, 1) == 1;
    d.totalSeats = row.nextInt("Route::totalSeats", 0);
    d.freeSeats = row.nextInt("Route::freeSeats", 0);
    const std::string date = row.next("Route::departureDate");
    d.departure = core::time::parseDateTime(date, row.next("Route::departureTime"));
    readExtra(row);

    core::io::RowReader chain(core::io::readRowLine(is, "Route::stations"), "->");
    do d.stationNames.push_back(chain.next("Route::stationName"));
    while (chain.hasNext());
    validate(d);
    data = d;
}

// ---------------------------------------------------------------- edit

void Route::edit() {
    std::cout << "Что изменить:\n1. Дату и время отправления\n2. Количество мест\n"
                 "3. Название поезда\n4. Скорость\n5. Цепочку станций\n0. Отмена\n";
    Data d = data;
    switch (core::io::inputInt(std::cin, "Выбор: ", "Route::edit", 0, 5)) {
        case 1:
            d.departure = readDeparture(std::cin, "Новая дата (ГГГГ-ММ-ДД): ", "Новое время (ЧЧ:ММ): ");
            break;
        case 2: {
            if (!d.seatAccounting) {
                std::cout << "На этом рейсе места не учитываются.\n";
                return;
            }
            const int booked = d.totalSeats - d.freeSeats;
            const int total = core::io::inputInt(std::cin, "Новое количество мест: ", "Route::totalSeats", 1);
            if (total < booked) {
                throw invalid("Мест меньше, чем уже куплено", core::ErrorCode::ValueOutOfRange, "Route::totalSeats");
            }
            d.totalSeats = total;
            d.freeSeats = total - booked;
            break;
        }
        case 3: d.trainName = core::io::inputLine(std::cin, "Новое название поезда: ", "Route::trainName"); break;
        case 4: d.speed = core::io::inputDouble(std::cin, "Новая скорость (км/ч): ", "Route::speed", 1.0); break;
        case 5: d.stationNames = readStationNames(std::cin, "Сколько станций (минимум 2): ", true); break;
        default: return;
    }
    validate(d);
    data = d;
}

} // namespace domain
