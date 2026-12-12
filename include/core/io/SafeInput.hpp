#pragma once

#include <iostream>
#include <limits>
#include <string>

namespace core::io {

// Все функции бросают core::ValidationException при некорректном вводе.
// Подсказка prompt печатается только если поток is — это std::cin.

int inputInt(std::istream& is, const char* prompt, const char* field,
             int minValue = std::numeric_limits<int>::min(),
             int maxValue = std::numeric_limits<int>::max());

double inputDouble(std::istream& is, const char* prompt, const char* field,
                   double minValue = std::numeric_limits<double>::lowest(),
                   double maxValue = std::numeric_limits<double>::max());

// Читает всю строку до '\n'; пустая строка считается ошибкой
std::string inputLine(std::istream& is, const char* prompt, const char* field);

// Принимает 1 или 0
bool inputBool(std::istream& is, const char* prompt, const char* field);

// Версии для консольного меню: повторяют запрос, пока не введено корректное значение
int promptInt(const char* prompt, int minValue, int maxValue);
double promptDouble(const char* prompt, double minValue, double maxValue);

} // namespace core::io