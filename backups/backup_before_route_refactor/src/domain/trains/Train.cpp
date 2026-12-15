#include "domain/trains/Train.hpp"

#include <cstdint>
#include <iomanip>
#include <sstream>

#include "core/exceptions/Exceptions.hpp"
#include "core/io/SafeInput.hpp"
#include "core/io/Format.hpp"

namespace domain {

namespace {


void checkStream(std::istream& is, const char* field) {
    if (!is) {
        throw core::ValidationException(
            "Ошибка чтения данных: файл повреждён или закончился",
            core::ErrorCode::ValidationError,
            field);
    }
}

} // namespace

Train::Train() : id(0), name("Не задано"), speed(0.0) {}

Train::Train(int id, const std::string& name, double speed) : id(0), speed(0.0) {
    setId(id);
    setName(name);
    setSpeed(speed);
}

int Train::getId() const noexcept { return id; }
const std::string& Train::getName() const noexcept { return name; }
double Train::getSpeed() const noexcept { return speed; }

void Train::setId(int id) {
    if (id <= 0) {
        throw core::ValidationException(
            "ID поезда должен быть положительным",
            core::ErrorCode::NonPositiveValue,
            "Train::id");
    }
    this->id = id;
}

void Train::setName(const std::string& name) {
    if (name.empty()) {
        throw core::ValidationException(
            "Название поезда не может быть пустым",
            core::ErrorCode::EmptyValue,
            "Train::name");
    }
    this->name = name;
}

void Train::setSpeed(double speed) {
    if (speed <= 0.0) {
        throw core::ValidationException(
            "Скорость поезда должна быть больше нуля",
            core::ErrorCode::NonPositiveValue,
            "Train::speed");
    }
    this->speed = speed;
}

TrainKind Train::kind() const noexcept { return TrainKind::Base; }

// ---------------------------------------------------------------- helpers

// ---------------------------------------------------------------- console

void Train::printTableHeader(std::ostream& os) const {
    os << '|';
    core::io::printCell(os, "ID", 5);
    core::io::printCell(os, "Название", 18);
    core::io::printCell(os, "Скорость", 10);
}

std::istream& operator>>(std::istream& is, Train& t) {
    t.setId(core::io::inputInt(is, "Введите ID поезда: ", "Train::id"));
    t.setName(core::io::inputLine(is, "Введите название поезда: ", "Train::name"));
    t.setSpeed(core::io::inputDouble(is, "Введите скорость (км/ч): ", "Train::speed"));
    return is;
}

std::ostream& operator<<(std::ostream& os, const Train& t) {
    os << '|';
    core::io::printCell(os, std::to_string(t.id), 5);
    core::io::printCell(os, t.name, 18);
    core::io::printCell(os, core::io::formatDouble(t.speed, 1), 10);
    return os;
}

// ---------------------------------------------------------------- files

// Формат текста: "id имя\nскорость"
void Train::writeText(std::ostream& os) const {
    os << id << ' ' << name << '\n' << speed;
}

void Train::readText(std::istream& is) {
    is >> *this;
}



// ---------------------------------------------------------------- edit

void Train::edit() {
    std::cout << "Что изменить:\n1. Название\n2. Скорость\n0. Отмена\n";
    switch (core::io::inputInt(std::cin, "Выбор: ", "Train::edit", 0, 2)) {
        case 1: setName(core::io::inputLine(std::cin, "Новое название: ", "Train::name")); break;
        case 2: setSpeed(core::io::inputDouble(std::cin, "Новая скорость (км/ч): ", "Train::speed")); break;
        default: break;
    }
}

} // namespace domain