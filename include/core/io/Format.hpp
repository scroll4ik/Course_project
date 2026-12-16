// include/core/io/Format.hpp
#pragma once

#include <cstddef>
#include <ostream>
#include <string>

#include "core/io/ConsoleEncoding.hpp"

namespace core::io {

// Деньги хранятся в копейках, чтобы не копить ошибки округления double
using Money = long long;

Money toMoney(double rubles);
std::string formatMoney(Money kopecks);  // «12.05»
std::string formatDouble(double value, int precision = 2);

// Длина одного UTF-8 символа по первому байту
std::size_t utf8Length(unsigned char lead);
// Видимая ширина символа: иероглифы, хангыль, полноширинные формы и эмодзи занимают две клетки
std::size_t charWidth(const std::string& text, std::size_t pos, std::size_t len);
std::size_t displayWidth(const std::string& text);

enum class Align { Left, Right };

// Текст ровно на width клеток: длинный обрезается по целым символам с «~» в конце
std::string fitText(const std::string& text, std::size_t width, Align align = Align::Left);

// Ячейка таблицы: отступы считаются по неокрашенному тексту, цвет добавляется после выравнивания
void printCell(std::ostream& os, const std::string& text, std::size_t width, Align align = Align::Left);
void printCell(std::ostream& os, const std::string& text, std::size_t width, Align align, Style style);

} // namespace core::io
