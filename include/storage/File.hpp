// include/storage/File.hpp
#pragma once

#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "core/exceptions/Exceptions.hpp"
#include "core/io/Table.hpp"

namespace storage {

class File {
public:
    explicit File(std::string path);
    ~File();

    File(const File&) = delete;
    File& operator=(const File&) = delete;

    static bool exists(const std::string& path);

    void openRead();
    void openWrite();
    void close() noexcept;
    bool isOpen() const noexcept;
    const std::string& path() const noexcept;

    // Прямой доступ для файлов без тегов (билеты, состояние)
    std::fstream& stream();
    void check(const char* action) const;

    // Формат: таблица без шапки; запись начинается со строки «тип | поля...»
    // (у рейса ниже идёт строка с цепочкой станций)
    template <typename T, typename Iterator>
    void writeAll(Iterator first, Iterator last) {
        requireOpen();
        for (; first != last; ++first) {
            file << static_cast<int>((*first)->kind()) << core::io::kColumnSep;
            (*first)->writeText(file);
            file << '\n';
        }
        checkStream("запись");
    }

    template <typename T>
    std::vector<std::unique_ptr<T>> readAll(const std::function<std::unique_ptr<T>(int)>& factory) {
        requireOpen();
        std::vector<std::unique_ptr<T>> result;
        while (file >> std::ws, file.peek() != std::char_traits<char>::eof()) {
            int tag = 0;
            char bar = 0;
            file >> tag >> bar;
            if (file.fail() || bar != '|') throwCorrupted("чтение типа записи");

            auto item = factory(tag);
            if (!item) throwCorrupted("неизвестный тип записи");
            item->readText(file);  // остаток строки; рейс читает и следующую строку с цепочкой
            checkStream("чтение записи");
            result.push_back(std::move(item));
        }
        return result;
    }

private:
    void requireOpen() const;
    void checkStream(const char* action) const;
    [[noreturn]] void throwCorrupted(const char* what) const;

    std::string filePath;
    mutable std::fstream file;
};

} // namespace storage