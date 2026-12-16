// include/core/io/Table.hpp
#pragma once

#include <algorithm>
#include <climits>
#include <istream>
#include <string>
#include <vector>

#include "core/exceptions/Exceptions.hpp"

namespace core::io {

// Файлы данных - таблицы без шапки: одна запись = одна строка, столбцы разделены « | »
inline constexpr const char* kColumnSep = " | ";

// Текст ячейки: разделитель столбцов внутри значения заменяется, чтобы не ломать строку
inline std::string cleanCell(std::string text) {
    std::replace(text.begin(), text.end(), '|', '/');
    return text;
}

// Следующая непустая строка файла
inline std::string readRowLine(std::istream& is, const char* field) {
    std::string line;
    while (std::getline(is, line)) {
        if (line.find_first_not_of(" \t\r") != std::string::npos) return line;
    }
    throw ValidationException("Неожиданный конец файла", ErrorCode::ValidationError, field);
}

inline std::string trimmed(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r");
    if (first == std::string::npos) return "";
    return s.substr(first, s.find_last_not_of(" \t\r") - first + 1);
}

// Разбор одной строки таблицы по столбцам
class RowReader {
public:
    explicit RowReader(const std::string& line, const std::string& separator = "|") {
        std::size_t start = 0;
        while (true) {
            const std::size_t end = line.find(separator, start);
            cells.push_back(trimmed(line.substr(start, end == std::string::npos ? end : end - start)));
            if (end == std::string::npos) break;
            start = end + separator.size();
        }
    }

    bool hasNext() const noexcept { return pos < cells.size(); }

    std::string next(const char* field) {
        if (pos >= cells.size() || cells[pos].empty()) {
            throw ValidationException("В строке таблицы не хватает значения", ErrorCode::EmptyValue, field);
        }
        return cells[pos++];
    }

    int nextInt(const char* field, int minValue = INT_MIN, int maxValue = INT_MAX) {
        const std::string text = next(field);
        std::size_t used = 0;
        int value = 0;
        try { value = std::stoi(text, &used); } catch (...) { used = 0; }
        if (used != text.size()) throw ValidationException("Ожидалось целое число", ErrorCode::ValidationError, field);
        if (value < minValue || value > maxValue) {
            throw ValidationException("Значение вне допустимого диапазона", ErrorCode::ValueOutOfRange, field);
        }
        return value;
    }

    double nextDouble(const char* field) {
        const std::string text = next(field);
        std::size_t used = 0;
        double value = 0.0;
        try { value = std::stod(text, &used); } catch (...) { used = 0; }
        if (used != text.size()) throw ValidationException("Ожидалось числовое значение", ErrorCode::ValidationError, field);
        return value;
    }

private:
    std::vector<std::string> cells;
    std::size_t pos = 0;
};

} // namespace core::io
