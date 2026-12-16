#include "core/io/SafeInput.hpp"

#include "core/exceptions/Exceptions.hpp"
namespace core::io {

namespace {

void showPrompt(std::istream& is, const char* prompt) {
    if (&is == &std::cin) {
        std::cout << prompt;
    }
}

// Сбрасывает флаги ошибок и выбрасывает остаток строки
void recover(std::istream& is) {
    is.clear();
    is.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

template <typename T>
T readNumber(std::istream& is, const char* prompt, const char* field,
             T minValue, T maxValue, const char* typeMessage) {
    showPrompt(is, prompt);

    T value{};
    if (!(is >> value)) {
        const bool eof = is.eof();
        recover(is);
        throw ValidationException(
            eof ? "Неожиданный конец ввода" : typeMessage,
            ErrorCode::ValidationError,
            field);
    }

    if (value < minValue || value > maxValue) {
        throw ValidationException(
            "Значение вне допустимого диапазона",
            ErrorCode::ValueOutOfRange,
            field);
    }
    if (&is == &std::cin) is.ignore(std::numeric_limits<std::streamsize>::max(), '\n');  // остаток строки
    return value;
}

} // namespace

int inputInt(std::istream& is, const char* prompt, const char* field,
             int minValue, int maxValue) {
    return readNumber<int>(is, prompt, field, minValue, maxValue,
                           "Ожидалось целое число");
}

double inputDouble(std::istream& is, const char* prompt, const char* field,
                   double minValue, double maxValue) {
    return readNumber<double>(is, prompt, field, minValue, maxValue,
                              "Ожидалось числовое значение");
}

std::string inputLine(std::istream& is, const char* prompt, const char* field) {
    showPrompt(is, prompt);

    std::string line;
    if (!std::getline(is >> std::ws, line)) {
        recover(is);
        throw ValidationException(
            "Неожиданный конец ввода",
            ErrorCode::ValidationError,
            field);
    }
    if (line.empty()) {
        throw ValidationException(
            "Строка не может быть пустой",
            ErrorCode::EmptyValue,
            field);
    }
    return line;
}

bool inputBool(std::istream& is, const char* prompt, const char* field) {
    return inputInt(is, prompt, field, 0, 1) == 1;
}

int promptInt(const char* prompt, int minValue, int maxValue) {
    while (true) {
        try {
            return inputInt(std::cin, prompt, "console", minValue, maxValue);
        } catch (const AppException& ex) {
            if (std::cin.eof()) throw;
            std::cout << "Ошибка: " << ex.what() << ". Повторите ввод.\n";
        }
    }
}

double promptDouble(const char* prompt, double minValue, double maxValue) {
    while (true) {
        try {
            return inputDouble(std::cin, prompt, "console", minValue, maxValue);
        } catch (const AppException& ex) {
            if (std::cin.eof()) throw;
            std::cout << "Ошибка: " << ex.what() << ". Повторите ввод.\n";
        }
    }
}

} // namespace core::io