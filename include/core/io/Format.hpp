// include/core/io/Format.hpp
#pragma once

#include <cmath>
#include <cstdint>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <string>

#include "core/io/ConsoleEncoding.hpp"

namespace core::io {

// Деньги хранятся в копейках, чтобы не копить ошибки округления double
using Money = long long;

inline Money toMoney(double rubles) { return std::llround(rubles * 100.0); }

inline std::string formatMoney(Money kopecks) {
    const char* sign = kopecks < 0 ? "-" : "";
    const Money value = kopecks < 0 ? -kopecks : kopecks;
    std::ostringstream oss;
    oss << sign << value / 100 << '.' << std::setw(2) << std::setfill('0') << value % 100;
    return oss.str();
}

inline std::string formatDouble(double value, int precision = 2) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << value;
    return oss.str();
}

// Длина одного UTF-8 символа по первому байту
inline std::size_t utf8Length(unsigned char lead) {
    if (lead >= 0xF0) return 4;
    if (lead >= 0xE0) return 3;
    if (lead >= 0xC0) return 2;
    return 1;
}

// Видимая ширина символа: иероглифы, хангыль, полноширинные формы и эмодзи занимают две клетки
inline std::size_t charWidth(const std::string& text, std::size_t pos, std::size_t len) {
    unsigned long code = static_cast<unsigned char>(text[pos]) & (len == 1 ? 0x7F : len == 2 ? 0x1F : len == 3 ? 0x0F : 0x07);
    for (std::size_t i = 1; i < len; ++i) code = (code << 6) | (static_cast<unsigned char>(text[pos + i]) & 0x3F);
    const bool wide = (code >= 0x1100 && code <= 0x115F) || (code >= 0x2E80 && code <= 0xA4CF) ||
                      (code >= 0xAC00 && code <= 0xD7A3) || (code >= 0xF900 && code <= 0xFAFF) ||
                      (code >= 0xFE30 && code <= 0xFE4F) || (code >= 0xFF00 && code <= 0xFF60) ||
                      (code >= 0xFFE0 && code <= 0xFFE6) || (code >= 0x1F300 && code <= 0x1FAFF) ||
                      (code >= 0x20000 && code <= 0x3FFFD);
    return wide ? 2 : 1;
}

inline std::size_t displayWidth(const std::string& text) {
    std::size_t width = 0;
    for (std::size_t pos = 0; pos < text.size();) {
        const std::size_t len = utf8Length(static_cast<unsigned char>(text[pos]));
        if (pos + len > text.size()) break;
        width += charWidth(text, pos, len);
        pos += len;
    }
    return width;
}

enum class Align { Left, Right };

// Текст ровно на width клеток: длинный обрезается по целым символам с «~» в конце
inline std::string fitText(const std::string& text, std::size_t width, Align align = Align::Left) {
    std::string result;
    std::size_t used = 0;
    if (displayWidth(text) <= width) {
        result = text;
        used = displayWidth(text);
    } else {
        for (std::size_t pos = 0; pos < text.size();) {
            const std::size_t len = utf8Length(static_cast<unsigned char>(text[pos]));
            const std::size_t w = charWidth(text, pos, len);
            if (used + w + 1 > width) break;  // одна клетка под «~»
            result.append(text, pos, len);
            used += w;
            pos += len;
        }
        result += '~';
        ++used;
    }
    const std::string pad(width - used, ' ');
    return align == Align::Left ? result + pad : pad + result;
}

// Ячейка таблицы: отступы считаются по неокрашенному тексту, цвет добавляется после выравнивания
inline void printCell(std::ostream& os, const std::string& text, std::size_t width,
                      Align align = Align::Left) {
    os << ' ' << fitText(text, width, align) << " |";
}

inline void printCell(std::ostream& os, const std::string& text, std::size_t width, Align align, Style style) {
    os << ' ' << paint(fitText(text, width, align), style) << " |";
}

} // namespace core::io
