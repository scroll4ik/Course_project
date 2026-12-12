// src/domain/routes/Route.cpp
#include "domain/routes/Route.hpp"

#include <cctype>
#include <cstdint>

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Format.hpp"
#include "core/io/SafeInput.hpp"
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
    : id(0), train(nullptr), pendingTrainId(0), origin(), destination(),
      departureDate("2000-01-01"), departureTime("00:00"),
      ticketPrice(0.0), seatAccounting(true), totalSeats(0), freeSeats(0) {}

Route::Route(int id, Train* train,
             const std::string& origin, const std::string& destination,
             const std::string& departureDate, const std::string& departureTime,
             double ticketPrice, bool seatAccounting, int totalSeats)
    : Route() {
    setId(id);
    setTrain(train);
    setOrigin(origin);
    setDestination(destination);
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
const std::string& Route::getOrigin() const noexcept { return origin; }
const std::string& Route::getDestination() const noexcept { return destination; }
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

void Route::setOrigin(const std::string& origin) {
    if (origin.empty()) {
        throw core::ValidationException("Начальная станция не может быть пустой",
                                        core::ErrorCode::EmptyValue, "Route::origin");
    }
    this->origin = origin;
}

void Route::setDestination(const std::string& destination) {
    if (destination.empty()) {
        throw core::ValidationException("Конечная станция не может быть пустой",
                                        core::ErrorCode::EmptyValue, "Route::destination");
    }
    this->destination = destination;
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
    if (!origin.empty() && origin == destination) {
        throw core::ValidationException("Начальная и конечная станции совпадают",
                                        core::ErrorCode::ValueOutOfRange, "Route::destination");
    }
}

void Route::printTableHeader(std::ostream& os) const {
    os << '|';
    core::io::printCell(os, "ID", 5);
    core::io::printCell(os, "Поезд", 7);
    core::io::printCell(os, "Откуда", 16);
    core::io::printCell(os, "Куда", 16);
    core::io::printCell(os, "Дата", 11);
    core::io::printCell(os, "Время", 6);
    core::io::printCell(os, "Цена", 9);
    core::io::printCell(os, "Места", 9);
}

std::istream& operator>>(std::istream& is, Route& r) {
    r.setId(core::io::inputInt(is, "Введите ID маршрута: ", "Route::id"));
    r.pendingTrainId = core::io::inputInt(is, "Введите ID поезда: ", "Route::trainId");
    r.train = nullptr;
    r.setOrigin(core::io::inputLine(is, "Начальная станция: ", "Route::origin"));
    r.setDestination(core::io::inputLine(is, "Конечная станция: ", "Route::destination"));
    r.setDepartureDate(core::io::inputLine(is, "Дата отправления (ГГГГ-ММ-ДД): ",
                                           "Route::departureDate"));
    r.setDepartureTime(core::io::inputLine(is, "Время отправления (ЧЧ:ММ): ",
                                           "Route::departureTime"));
    r.setTicketPrice(core::io::inputDouble(is, "Цена билета: ", "Route::ticketPrice", 0.0));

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
    core::io::printCell(os, r.origin, 16);
    core::io::printCell(os, r.destination, 16);
    core::io::printCell(os, r.departureDate, 11);
    core::io::printCell(os, r.departureTime, 6);
    core::io::printCell(os, core::io::formatDouble(r.ticketPrice, 2), 9);
    core::io::printCell(os, r.seatAccounting
        ? std::to_string(r.freeSeats) + "/" + std::to_string(r.totalSeats)
        : std::string("-"), 9);
    return os;
}

void Route::writeText(std::ostream& os) const {
    os << id << ' ' << getTrainId() << ' ' << (seatAccounting ? 1 : 0) << ' '
       << totalSeats << ' ' << freeSeats << ' ' << ticketPrice << '\n'
       << departureDate << '\n'
       << departureTime << '\n'
       << origin << '\n'
       << destination;
}

void Route::readText(std::istream& is) {
    setId(core::io::inputInt(is, "", "Route::id"));
    pendingTrainId = core::io::inputInt(is, "", "Route::trainId");
    if (pendingTrainId <= 0) {
        throw core::ValidationException("ID поезда должен быть положительным",
                                        core::ErrorCode::NonPositiveValue, "Route::trainId");
    }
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
    setOrigin(core::io::inputLine(is, "", "Route::origin"));
    setDestination(core::io::inputLine(is, "", "Route::destination"));
    validateConsistency();
}

void Route::writeBinary(std::ostream& os) const {
    core::io::writeRaw(os, id);
    core::io::writeRaw(os, getTrainId());
    core::io::writeRaw(os, static_cast<std::uint8_t>(seatAccounting ? 1 : 0));
    core::io::writeRaw(os, totalSeats);
    core::io::writeRaw(os, freeSeats);
    core::io::writeRaw(os, ticketPrice);
    core::io::writeString(os, departureDate);
    core::io::writeString(os, departureTime);
    core::io::writeString(os, origin);
    core::io::writeString(os, destination);
}

void Route::readBinary(std::istream& is) {
    const int idValue = core::io::readRaw<int>(is);
    const int trainValue = core::io::readRaw<int>(is);
    const std::uint8_t accounting = core::io::readRaw<std::uint8_t>(is);
    const int total = core::io::readRaw<int>(is);
    const int freeCount = core::io::readRaw<int>(is);
    const double price = core::io::readRaw<double>(is);
    const std::string date = core::io::readString(is);
    const std::string time = core::io::readString(is);
    const std::string from = core::io::readString(is);
    const std::string to = core::io::readString(is);
    core::io::requireStream(is, "Route::readBinary");
    if (accounting > 1) {
        throw core::FileException("Недопустимое значение флага в файле",
                                  core::ErrorCode::FileCorrupted, "Route::readBinary");
    }
    if (trainValue <= 0) {
        throw core::ValidationException("ID поезда должен быть положительным",
                                        core::ErrorCode::NonPositiveValue, "Route::trainId");
    }

    setId(idValue);
    pendingTrainId = trainValue;
    train = nullptr;
    setTicketPrice(price);
    setSeatAccounting(accounting == 1);
    setTotalSeats(total);
    setFreeSeats(freeCount);
    setDepartureDate(date);
    setDepartureTime(time);
    setOrigin(from);
    setDestination(to);
    validateConsistency();
}

} // namespace domain