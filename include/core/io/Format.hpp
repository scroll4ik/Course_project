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

template <typename V>
void writeRaw(std::ostream& os, const V& value) {
    os.write(reinterpret_cast<const char*>(&value), sizeof(V));
}

template <typename V>
V readRaw(std::istream& is) {
    V value{};
    is.read(reinterpret_cast<char*>(&value), sizeof(V));
    return value;
}

inline void writeString(std::ostream& os, const std::string& text) {
    writeRaw(os, static_cast<std::uint32_t>(text.size()));
    os.write(text.data(), static_cast<std::streamsize>(text.size()));
}

inline std::string readString(std::istream& is) {
    constexpr std::uint32_t maxLength = 1u << 20;
    const std::uint32_t length = readRaw<std::uint32_t>(is);
    if (!is || length > maxLength) {
        throw FileException("Повреждённая строка в файле",
                            ErrorCode::FileCorrupted, "readString");
    }
    std::string text(length, '\0');
    is.read(text.data(), static_cast<std::streamsize>(length));
    return text;
}

inline void requireStream(std::istream& is, const char* context) {
    if (!is) {
        throw FileException("Ошибка чтения данных: файл повреждён или закончился",
                            ErrorCode::FileCorrupted, context);
    }
}
} // namespace core::io