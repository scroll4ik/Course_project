// include/core/io/Table.hpp
#pragma once

#include <climits>
#include <istream>
#include <string>
#include <vector>

namespace core::io {

// Файлы данных - таблицы без шапки: одна запись = одна строка, столбцы разделены « | »
inline constexpr const char* kColumnSep = " | ";

// Текст ячейки: разделитель столбцов внутри значения заменяется, чтобы не ломать строку
std::string cleanCell(std::string text);
// Следующая непустая строка файла
std::string readRowLine(std::istream& is, const char* field);
std::string trimmed(const std::string& s);

// Разбор одной строки таблицы по столбцам
class RowReader {
public:
    explicit RowReader(const std::string& line, const std::string& separator = "|");

    bool hasNext() const noexcept;
    std::string next(const char* field);
    int nextInt(const char* field, int minValue = INT_MIN, int maxValue = INT_MAX);
    double nextDouble(const char* field);

private:
    std::vector<std::string> cells;
    std::size_t pos = 0;
};

} // namespace core::io
