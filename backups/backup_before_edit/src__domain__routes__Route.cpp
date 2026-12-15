// src/domain/routes/Route.cpp
#include "domain/routes/Route.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"
#include "domain/stations/Station.hpp"
#include "domain/trains/Train.hpp"

namespace domain {

namespace {

bool allDigits(const std::string& text, std::size_t from, std::size_t count) {
    for (std::size_t i = from; i < from + count; ++i) {
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) return false;
    }
    return true;
}

bool isValidDate(const std::string& text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') return false;
    if (!allDigits(text, 0, 4) || !allDigits(text, 5, 2) || !allDigits(text, 8, 2)) {
        return false;
    }
    const int year = std::stoi(text.substr(0, 4));
    const int month = std::stoi(text.substr(5, 2));
    const int day = std::stoi(text.substr(8, 2));
    if (month < 1 || month > 12 || day < 1) return false;

    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    const int limit = days[month - 1] + ((month == 2 && leap) ? 1 : 0);
    return day <= limit;
}

bool isValidTime(const std::string& text) {
    if (text.size() != 5 || text[2] != ':') return false;
    if (!allDigits(text, 0, 2) || !allDigits(text, 3, 2)) return false;
    return std::stoi(text.substr(0, 2)) <= 23 && std::stoi(text.substr(3, 2)) <= 59;
}

} // namespace

Route::Route()
    : id(0), train(nullptr), pendingTrainId(0), stations(), pendingStationIds(),
      departureDate("2000-01-01"), departureTime("00:00"),
      ticketPrice(0.0), seatAccounting(true), totalSeats(0), freeSeats(0) {}

Route::Route(int id, Train* train, const std::vector<Station*>& stations,
             const std::string& departureDate, const std::string& departureTime,
             double ticketPrice, bool seatAccounting, int totalSeats)
    : Route() {
    setId(id);
    setTrain(train);
    setStations(stations);
    setDepartureDate(departureDate);
    setDepartureTime(departureTime);
    setTicketPrice(ticketPrice);
    setSeatAccounting(seatAccounting);
    setTotalSeats(totalSeats);
    setFreeSeats(totalSeats);
    validateConsistency();
}

int Route::getId() const noexcept { return id; }
Train* Route::getTrain() const noexcept { return train; }
int Route::getTrainId() const noexcept { return train ? train->getId() : pendingTrainId; }
int Route::getPendingTrainId() const noexcept { return pendingTrainId; }
const std::vector<Station*>& Route::getStations() const noexcept { return stations; }
const std::vector<int>& Route::getPendingStationIds() const noexcept { return pendingStationIds; }

const std::string& Route::getOrigin() const {
    if (stations.empty()) {
        throw core::StorageException("Станции маршрута не привязаны",
                                     core::ErrorCode::NotFound, "Route::getOrigin");
    }
    return stations.front()->getName();
}

const std::string& Route::getDestination() const {
    if (stations.empty()) {
        throw core::StorageException("Станции маршрута не привязаны",
                                     core::ErrorCode::NotFound, "Route::getDestination");
    }
    return stations.back()->getName();
}

const std::string& Route::getDepartureDate() const noexcept { return departureDate; }
const std::string& Route::getDepartureTime() const noexcept { return departureTime; }
double Route::getTicketPrice() const noexcept { return ticketPrice; }
bool Route::isSeatAccounting() const noexcept { return seatAccounting; }
int Route::getTotalSeats() const noexcept { return totalSeats; }
int Route::getFreeSeats() const noexcept { return freeSeats; }

void Route::setId(int id) {
    if (id <= 0) {
        throw core::ValidationException("ID маршрута должен быть положительным",
                                        core::ErrorCode::NonPositiveValue, "Route::id");
    }
    this->id = id;
}

void Route::setTrain(Train* train) {
    if (!train) {
        throw core::ValidationException("Маршрут должен ссылаться на существующий поезд",
                                        core::ErrorCode::EmptyValue, "Route::train");
    }
    this->train = train;
    this->pendingTrainId = train->getId();
}

void Route::bindTrain(Train* train) {
    if (!train || train->getId() != pendingTrainId) {
        throw core::StorageException("Не найден поезд для восстановления ссылки маршрута",
                                     core::ErrorCode::NotFound, "Route::bindTrain");
    }
    this->train = train;
}

// Проверка списка ID: минимум две станции, ID положительные и не повторяются
void Route::checkStationIds(const std::vector<int>& ids) {
    if (ids.size() < 2) {
        throw core::ValidationException("В маршруте должно быть не меньше двух станций",
                                        core::ErrorCode::ValueOutOfRange, "Route::stations");
    }
    for (std::size_t i = 0; i < ids.size(); ++i) {
        if (ids[i] <= 0) {
            throw core::ValidationException("ID станции должен быть положительным",
                                            core::ErrorCode::NonPositiveValue, "Route::stations");
        }
        if (std::find(ids.begin() + static_cast<std::ptrdiff_t>(i) + 1, ids.end(), ids[i]) != ids.end()) {
            throw core::ValidationException("Станция повторяется в маршруте",
                                            core::ErrorCode::ValueOutOfRange, "Route::stations");
        }
    }
}

void Route::setStations(const std::vector<Station*>& list) {
    std::vector<int> ids;
    for (const Station* s : list) {
        if (!s) {
            throw core::ValidationException("Пустая станция в маршруте",
                                            core::ErrorCode::EmptyValue, "Route::stations");
        }
        ids.push_back(s->getId());
    }
    checkStationIds(ids);
    stations = list;
    pendingStationIds = std::move(ids);
}

void Route::bindStations(const std::vector<Station*>& list) {
    if (list.size() != pendingStationIds.size()) {
        throw core::StorageException("Число станций не совпадает с прочитанным маршрутом",
                                     core::ErrorCode::NotFound, "Route::bindStations");
    }
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (!list[i] || list[i]->getId() != pendingStationIds[i]) {
            throw core::StorageException("Не найдена станция для восстановления ссылки маршрута",
                                         core::ErrorCode::NotFound, "Route::bindStations");
        }
    }
    stations = list;
}

void Route::setDepartureDate(const std::string& departureDate) {
    if (!isValidDate(departureDate)) {
        throw core::ValidationException("Дата должна быть в формате ГГГГ-ММ-ДД",
                                        core::ErrorCode::ValueOutOfRange, "Route::departureDate");
    }
    this->departureDate = departureDate;
}

void Route::setDepartureTime(const std::string& departureTime) {
    if (!isValidTime(departureTime)) {
        throw core::ValidationException("Время должно быть в формате ЧЧ:ММ (00:00-23:59)",
                                        core::ErrorCode::ValueOutOfRange, "Route::departureTime");
    }
    this->departureTime = departureTime;
}

void Route::setTicketPrice(double ticketPrice) {
    if (ticketPrice < 0.0) {
        throw core::ValidationException("Цена билета не может быть отрицательной",
                                        core::ErrorCode::ValueOutOfRange, "Route::ticketPrice");
    }
    this->ticketPrice = ticketPrice;
}

void Route::setSeatAccounting(bool seatAccounting) {
    this->seatAccounting = seatAccounting;
    if (!seatAccounting) {
        totalSeats = 0;
        freeSeats = 0;
    }
}

void Route::setTotalSeats(int totalSeats) {
    if (totalSeats < 0 || (!seatAccounting && totalSeats != 0)) {
        throw core::ValidationException(
            seatAccounting ? "Количество мест не может быть отрицательным"
                           : "Учёт мест отключён для этого маршрута",
            core::ErrorCode::ValueOutOfRange, "Route::totalSeats");
    }
    this->totalSeats = totalSeats;
    if (freeSeats > totalSeats) freeSeats = totalSeats;
}

void Route::setFreeSeats(int freeSeats) {
    if (freeSeats < 0 || freeSeats > totalSeats) {
        throw core::ValidationException("Свободных мест должно быть от 0 до общего числа мест",
                                        core::ErrorCode::ValueOutOfRange, "Route::freeSeats");
    }
    this->freeSeats = freeSeats;
}

bool Route::visits(const Station* station) const noexcept {
    return std::find(stations.begin(), stations.end(), station) != stations.end();
}

std::size_t Route::indexOf(int stationId) const noexcept {
    for (std::size_t i = 0; i < stations.size(); ++i) {
        if (stations[i]->getId() == stationId) return i;
    }
    return npos;
}

double Route::priceBetween(std::size_t from, std::size_t to) const {
    if (from >= to || to >= stations.size()) {
        throw core::ValidationException("Неверный участок маршрута",
                                        core::ErrorCode::ValueOutOfRange, "Route::priceBetween");
    }
    return ticketPrice * static_cast<double>(to - from) / static_cast<double>(stations.size() - 1);
}

bool Route::hasFreeSeats(int count) const noexcept {
    return !seatAccounting || freeSeats >= count;
}

void Route::bookSeats(int count) {
    if (count <= 0) {
        throw core::ValidationException("Число бронируемых мест должно быть больше нуля",
                                        core::ErrorCode::NonPositiveValue, "Route::bookSeats");
    }
    if (!seatAccounting) return;
    if (count > freeSeats) {
        throw core::AppException("Недостаточно свободных мест",
                                 core::ErrorCode::NoFreeSeats, "Route::bookSeats");
    }
    freeSeats -= count;
}

void Route::releaseSeats(int count) {
    if (count <= 0) {
        throw core::ValidationException("Число освобождаемых мест должно быть больше нуля",
                                        core::ErrorCode::NonPositiveValue, "Route::releaseSeats");
    }
    if (!seatAccounting) return;
    if (freeSeats + count > totalSeats) {
        throw core::ValidationException("Нельзя освободить больше мест, чем было занято",
                                        core::ErrorCode::ValueOutOfRange, "Route::releaseSeats");
    }
    freeSeats += count;
}

void Route::validateConsistency() const {
    if (seatAccounting && totalSeats == 0) {
        throw core::ValidationException("При включённом учёте мест их число должно быть больше нуля",
                                        core::ErrorCode::NonPositiveValue, "Route::totalSeats");
    }
    checkStationIds(pendingStationIds);
}

void Route::printTableHeader(std::ostream& os) const {
    os << '|';
    core::io::printCell(os, "ID", 5);
    core::io::printCell(os, "Поезд", 7);
    core::io::printCell(os, "Откуда", 16);
    core::io::printCell(os, "Куда", 16);
    core::io::printCell(os, "Станций", 8);
    core::io::printCell(os, "Дата", 11);
    core::io::printCell(os, "Время", 6);
    core::io::printCell(os, "Цена", 9);
    core::io::printCell(os, "Места", 9);
}

std::istream& operator>>(std::istream& is, Route& r) {
    r.setId(core::io::inputInt(is, "Введите ID маршрута: ", "Route::id"));
    r.pendingTrainId = core::io::inputInt(is, "Введите ID поезда: ", "Route::trainId", 1);
    r.train = nullptr;

    const int count = core::io::inputInt(is, "Сколько станций в маршруте (минимум 2): ",
                                         "Route::stations", 2);
    std::vector<int> ids;
    for (int i = 0; i < count; ++i) {
        const std::string prompt = "ID станции №" + std::to_string(i + 1) + ": ";
        ids.push_back(core::io::inputInt(is, prompt.c_str(), "Route::stationId", 1));
    }
    Route::checkStationIds(ids);
    r.pendingStationIds = std::move(ids);
    r.stations.clear();

    r.setDepartureDate(core::io::inputLine(is, "Дата отправления (ГГГГ-ММ-ДД): ",
                                           "Route::departureDate"));
    r.setDepartureTime(core::io::inputLine(is, "Время отправления (ЧЧ:ММ): ",
                                           "Route::departureTime"));
    r.setTicketPrice(core::io::inputDouble(is, "Цена билета (весь маршрут): ",
                                           "Route::ticketPrice", 0.0));

    const bool accounting = core::io::inputBool(
        is, "Учитывать места (1 - да, 0 - нет, для пригородного): ", "Route::seatAccounting");
    r.setSeatAccounting(accounting);
    if (accounting) {
        r.setTotalSeats(core::io::inputInt(is, "Количество мест: ", "Route::totalSeats", 1));
        r.setFreeSeats(r.getTotalSeats());
    }
    r.validateConsistency();
    return is;
}

std::ostream& operator<<(std::ostream& os, const Route& r) {
    os << '|';
    core::io::printCell(os, std::to_string(r.id), 5);
    core::io::printCell(os, std::to_string(r.getTrainId()), 7);
    core::io::printCell(os, r.stations.empty() ? std::string("-") : r.getOrigin(), 16);
    core::io::printCell(os, r.stations.empty() ? std::string("-") : r.getDestination(), 16);
    core::io::printCell(os, std::to_string(r.pendingStationIds.size()), 8);
    core::io::printCell(os, r.departureDate, 11);
    core::io::printCell(os, r.departureTime, 6);
    core::io::printCell(os, core::io::formatDouble(r.ticketPrice, 2), 9);
    core::io::printCell(os, r.seatAccounting
        ? std::to_string(r.freeSeats) + "/" + std::to_string(r.totalSeats)
        : std::string("-"), 9);
    return os;
}

// Формат записи:
// id trainId accounting total free price
// дата
// время
// n id1 id2 ... idn
void Route::writeText(std::ostream& os) const {
    os << id << ' ' << getTrainId() << ' ' << (seatAccounting ? 1 : 0) << ' '
       << totalSeats << ' ' << freeSeats << ' ' << ticketPrice << '\n'
       << departureDate << '\n'
       << departureTime << '\n'
       << pendingStationIds.size();
    for (int stationId : pendingStationIds) os << ' ' << stationId;
}

void Route::readText(std::istream& is) {
    setId(core::io::inputInt(is, "", "Route::id"));
    pendingTrainId = core::io::inputInt(is, "", "Route::trainId", 1);
    train = nullptr;

    const bool accounting = core::io::inputBool(is, "", "Route::seatAccounting");
    const int total = core::io::inputInt(is, "", "Route::totalSeats", 0);
    const int freeCount = core::io::inputInt(is, "", "Route::freeSeats", 0);
    setTicketPrice(core::io::inputDouble(is, "", "Route::ticketPrice", 0.0));

    setSeatAccounting(accounting);
    setTotalSeats(total);
    setFreeSeats(freeCount);

    setDepartureDate(core::io::inputLine(is, "", "Route::departureDate"));
    setDepartureTime(core::io::inputLine(is, "", "Route::departureTime"));

    const int count = core::io::inputInt(is, "", "Route::stations", 2);
    std::vector<int> ids;
    for (int i = 0; i < count; ++i) {
        ids.push_back(core::io::inputInt(is, "", "Route::stationId", 1));
    }
    pendingStationIds = std::move(ids);
    stations.clear();
    validateConsistency();
}

double Route::calculatePriceAdvanced(std::size_t from, std::size_t to,
                                     double seasonalMultiplier, bool isDiscountEligible) const {
    if (!train) {
        throw core::StorageException("Поезд маршрута не привязан",
                                     core::ErrorCode::NotFound, "Route::calculatePriceAdvanced");
    }
    if (from >= to || to >= stations.size()) {
        throw core::ValidationException("Неверный участок маршрута",
                                        core::ErrorCode::ValueOutOfRange,
                                        "Route::calculatePriceAdvanced");
    }
    if (!stopsAt(from) || !stopsAt(to)) {
        throw core::ValidationException("Рейс не останавливается на выбранной станции",
                                        core::ErrorCode::ValueOutOfRange,
                                        "Route::calculatePriceAdvanced");
    }

    // Сумма цен перегонов по цепочке станций
    double baseCost = 0.0;
    for (std::size_t i = from; i < to; ++i) {
        baseCost += priceBetween(i, i + 1);
    }

    switch (train->kind()) {
        case TrainKind::Commuter:     baseCost *= 0.8; break;
        case TrainKind::LongDistance: baseCost *= 1.2; break;
        case TrainKind::HighSpeed:    baseCost *= 1.5; break;
        default: break;
    }

    double adjustedCost = baseCost * (seasonalMultiplier > 0.0 ? seasonalMultiplier : 1.0);

    if (isDiscountEligible) {
        adjustedCost *= 0.8;    // скидка 20 %
    } else {
        adjustedCost += 150.0;  // сервисный сбор
    }

    return (adjustedCost < 50.0) ? 50.0 : adjustedCost;
}

} // namespace domain
