#pragma once

#include <cstdint>
#include <iomanip>
#include <istream>
#include <ostream>
#include <sstream>
#include <string>

#include "core/exceptions/Exceptions.hpp"

namespace core::io {

inline std::string fitUtf8(const std::string& text, std::size_t width) {
    std::size_t charCount = 0;
    std::size_t bytePos = 0;
    while (bytePos < text.size()) {
        const unsigned char c = static_cast<unsigned char>(text[bytePos]);
        if ((c & 0xC0) != 0x80) {
            if (charCount == width) break;
            ++charCount;
        }
        ++bytePos;
    }
    std::string result = text.substr(0, bytePos);
    if (charCount < width) result.append(width - charCount, ' ');
    return result;
}

inline void printCell(std::ostream& os, const std::string& text, std::size_t width) {
    os << ' ' << fitUtf8(text, width) << " |";
}

inline std::string formatDouble(double value, int precision = 2) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << value;
    return oss.str();
}


} // namespace core::io