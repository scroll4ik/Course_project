// include/storage/File.hpp
#pragma once

#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "core/exceptions/Exceptions.hpp"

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
    const std::string& path() const noexcept { return filePath; }

    // Прямой доступ для файлов без тегов (билеты, состояние)
    std::fstream& stream() { requireOpen(); return file; }
    void check(const char* action) const { checkStream(action); }

    // Формат: первая строка - число записей; затем для каждой записи тег типа и поля
    template <typename T, typename Iterator>
    void writeAll(Iterator first, Iterator last) {
        requireOpen();
        const auto count = static_cast<std::size_t>(std::distance(first, last));
        file << count << '\n';
        for (; first != last; ++first) {
            file << static_cast<int>((*first)->kind()) << '\n';
            (*first)->writeText(file);
            file << '\n';
        }
        checkStream("запись");
    }

    template <typename T>
    std::vector<std::unique_ptr<T>> readAll(const std::function<std::unique_ptr<T>(int)>& factory) {
        requireOpen();
        std::size_t count = 0;
        file >> count;
        checkStream("чтение заголовка");

        std::vector<std::unique_ptr<T>> result;
        result.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {
            int tag = 0;
            file >> tag;
            checkStream("чтение типа записи");

            auto item = factory(tag);
            if (!item) throwCorrupted("неизвестный тип записи");
            item->readText(file);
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